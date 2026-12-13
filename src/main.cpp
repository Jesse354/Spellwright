// Stage 3b: the crafting flow.
//
// The player opens the Grimoire (by reading the book, or with a hotkey while carrying it), picks a known
// spell, names it, scales its magnitude and duration, optionally adds up to two more spells, and confirms.
// Every step is a vanilla message box. The new spell is a copy of the chosen spells' effects, so it keeps
// their casting type, delivery and area.

#include "Persistence.h"
#include "Slots.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <format>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

namespace logger = SKSE::log;

namespace
{
	using namespace Spellwright;

	constexpr std::uint32_t kGrimoireLocalID = 0xDE3;  // the book in Spellwright.esp
	constexpr int           kPctMin = 25;
	constexpr int           kPctMax = 300;
	constexpr int           kPctStep = 25;
	constexpr int           kButtonOffset = 4;  // added by the game to the pressed button, removed again below

	std::uint32_t g_hotkey = 34;  // DirectInput scan code, 34 = G. Set in Data/SKSE/Plugins/Spellwright.ini

	// ----- Settings -----------------------------------------------------------------------------------

	void LoadSettings()
	{
		std::ifstream in("Data\\SKSE\\Plugins\\Spellwright.ini");
		if (!in) {
			logger::info("No Spellwright.ini found, so the hotkey stays at scan code {}.", g_hotkey);
			return;
		}
		std::string line;
		while (std::getline(in, line)) {
			line.erase(std::remove_if(line.begin(), line.end(), [](unsigned char c) { return std::isspace(c); }), line.end());
			constexpr std::string_view key = "Hotkey=";
			if (line.size() > key.size() && IEquals(std::string_view(line).substr(0, key.size()), key)) {
				try {
					g_hotkey = static_cast<std::uint32_t>(std::stoul(line.substr(key.size())));
				} catch (...) {
					logger::warn("Spellwright.ini: could not read the hotkey from '{}'.", line);
				}
			}
		}
		logger::info("Hotkey scan code is {}.", g_hotkey);
	}

	// ----- Message boxes ------------------------------------------------------------------------------

	class BoxCallback : public RE::IMessageBoxCallback
	{
	public:
		BoxCallback(std::function<void(int)> a_handler, int a_buttonCount) :
			handler(std::move(a_handler)), buttonCount(a_buttonCount)
		{}

		void Run(std::uint8_t a_button) override
		{
			const int raw = a_button;
			const int index = raw >= kButtonOffset ? raw - kButtonOffset : raw;
			logger::info("Message box answered: raw {}, button {}.", raw, index);
			if (handler) {
				handler(index >= 0 && index < buttonCount ? index : -1);  // -1 = closed without a button
			}
		}

	private:
		std::function<void(int)> handler;
		int                      buttonCount;
	};

	void ShowBox(const std::string& a_body, const std::vector<std::string>& a_buttons, std::function<void(int)> a_handler)
	{
		auto* data = RE::UIMessageDataFactory::Create<RE::MessageBoxData>();
		if (!data) {
			logger::error("Could not create a message box.");
			return;
		}
		data->bodyText = a_body.c_str();
		for (const auto& button : a_buttons) {
			data->buttonText.emplace_back(button.c_str());
		}
		data->warningType = 10;
		data->buttonPressOffset = static_cast<std::uint8_t>(kButtonOffset);
		data->callback = RE::BSTSmartPointer<RE::IMessageBoxCallback>(
			new BoxCallback(std::move(a_handler), static_cast<int>(a_buttons.size())));
		logger::info("Showing a message box with {} button(s).", a_buttons.size());
		RE::MessageBoxMenu::QueueMessage(data);
	}

	void Notify(const std::string& a_text)
	{
		RE::SendHUDMessage::ShowHUDMessage(a_text.c_str());
	}

	// ----- The draft ----------------------------------------------------------------------------------

	enum class Step
	{
		Choose,
		Name,
		Magnitude,
		Duration,
		AddMore,
		Review
	};

	struct Pick
	{
		RE::SpellItem* spell{ nullptr };
		int            magnitudePct{ 100 };
		int            durationPct{ 100 };
	};

	struct Draft
	{
		std::string                 name;
		std::vector<Pick>           picks;  // spells already tweaked and added
		Pick                        current;  // the spell being chosen or tweaked
		std::vector<RE::SpellItem*> candidates;
		std::size_t                 cursor{ 0 };
		int                         page{ 0 };
		int                         school{ -1 };  // -1 = choosing a school
		int                         spellPage{ 0 };
		std::vector<Step>           history;
		Step                        step{ Step::Choose };
	};

	Draft g_draft;

	std::string CastingText(RE::MagicSystem::CastingType a_type)
	{
		return a_type == RE::MagicSystem::CastingType::kConcentration ? "Concentration" : "Fire and forget";
	}

	std::string DeliveryText(RE::MagicSystem::Delivery a_delivery)
	{
		switch (a_delivery) {
		case RE::MagicSystem::Delivery::kSelf:
			return "Self";
		case RE::MagicSystem::Delivery::kTouch:
			return "Touch";
		default:
			return "Aimed";
		}
	}

	// One line describing an effect with a magnitude and duration scale applied.
	bool DurationUsed(const RE::SpellItem* a_spell, const RE::Effect* a_effect)
	{
		// Duration only applies to effects that really last: more than one second in the source spell.
		// Instant effects (most Destruction spells, healing) and concentration spells have no duration step.
		return a_spell->GetCastingType() != RE::MagicSystem::CastingType::kConcentration && EffectUsesDuration(a_effect) &&
		       a_effect->effectItem.duration > 1;
	}

	std::string EffectLine(const RE::SpellItem* a_spell, const RE::Effect* a_effect, int a_magnitudePct, int a_durationPct)
	{
		const float magnitude = a_effect->effectItem.magnitude *
		                        (EffectUsesMagnitude(a_effect) ? static_cast<float>(a_magnitudePct) / 100.0f : 1.0f);
		std::string line = a_effect->baseEffect->GetName();
		if (EffectUsesMagnitude(a_effect) && magnitude > 0.0f) {
			line += std::format(", magnitude {:.0f}", magnitude);
		}
		if (DurationUsed(a_spell, a_effect)) {
			const auto duration = static_cast<std::uint32_t>(std::lround(
				static_cast<float>(a_effect->effectItem.duration) * static_cast<float>(a_durationPct) / 100.0f));
			line += std::format(", {} s", (std::max)(duration, 1u));
		}
		if (a_effect->effectItem.area > 0) {
			line += std::format(", {} ft area", a_effect->effectItem.area);
		}
		return line;
	}

	std::string SpellEffectLines(const Pick& a_pick)
	{
		std::string text;
		for (const auto* effect : a_pick.spell->effects) {
			if (EffectIsVisible(effect)) {
				text += "\n  " + EffectLine(a_pick.spell, effect, a_pick.magnitudePct, a_pick.durationPct);
			}
		}
		return text;
	}

	bool MagnitudeApplies(const RE::SpellItem* a_spell)
	{
		for (const auto* effect : a_spell->effects) {
			if (EffectUsesMagnitude(effect) && effect->effectItem.magnitude > 0.0f) {
				return true;
			}
		}
		return false;
	}

	bool DurationApplies(const RE::SpellItem* a_spell)
	{
		for (const auto* effect : a_spell->effects) {
			if (DurationUsed(a_spell, effect)) {
				return true;
			}
		}
		return false;
	}

	// Turns the draft into a recipe. Every effect of every spell is copied, hidden ones included,
	// so the new spell behaves like its sources.
	Recipe MakeRecipe(const Draft& a_draft, std::uint32_t a_slot, bool a_includeCurrent)
	{
		std::vector<Pick> picks = a_draft.picks;
		if (a_includeCurrent && a_draft.current.spell) {
			picks.push_back(a_draft.current);
		}

		Recipe recipe;
		recipe.slot = a_slot;
		recipe.name = a_draft.name;
		if (picks.empty()) {
			return recipe;
		}
		recipe.castingType = static_cast<std::int32_t>(picks.front().spell->GetCastingType());
		recipe.delivery = static_cast<std::int32_t>(picks.front().spell->GetDelivery());

		for (const auto& pick : picks) {
			std::uint32_t index = 0;
			for (const auto* effect : pick.spell->effects) {
				const std::uint32_t thisIndex = index++;
				if (!effect || !effect->baseEffect) {
					continue;
				}
				EffectEntry entry;
				if (!MakeRef(effect->baseEffect, entry.effect) || !MakeRef(pick.spell, entry.sourceSpell)) {
					continue;
				}
				entry.sourceIndex = thisIndex;
				entry.magnitude = effect->effectItem.magnitude;
				entry.area = effect->effectItem.area;
				entry.duration = effect->effectItem.duration;
				if (EffectUsesMagnitude(effect)) {
					entry.magnitude *= static_cast<float>(pick.magnitudePct) / 100.0f;
				}
				if (DurationUsed(pick.spell, effect)) {
					entry.duration = (std::max)(1u, static_cast<std::uint32_t>(std::lround(
														static_cast<float>(effect->effectItem.duration) *
														static_cast<float>(pick.durationPct) / 100.0f)));
				}
				recipe.effects.push_back(std::move(entry));
			}
		}
		return recipe;
	}

	std::string CostText(bool a_includeCurrent)
	{
		const auto recipe = MakeRecipe(g_draft, 0, a_includeCurrent);
		Price      price;
		if (recipe.effects.empty() || !PriceRecipe(recipe, price)) {
			return "Cost: unknown";
		}
		const char* unit = recipe.castingType == static_cast<std::int32_t>(RE::MagicSystem::CastingType::kConcentration)
		                       ? " magicka per second"
		                       : " magicka";
		return std::format("Cost before perks: {}{}", static_cast<int>(std::lround(price.curved)), unit);
	}

	// ----- The steps ----------------------------------------------------------------------------------

	void ShowStep(Step a_step);

	void Cancel()
	{
		g_draft = Draft{};
		logger::info("Crafting cancelled.");
	}

	void Go(Step a_next)
	{
		g_draft.history.push_back(g_draft.step);
		g_draft.step = a_next;
		if (a_next == Step::Choose) {
			g_draft.school = -1;
			g_draft.spellPage = 0;
		}
		ShowStep(a_next);
	}

	// Moves from a tweak step to the next one that applies, or commits the spell.
	void Advance(Step a_after)
	{
		const auto* spell = g_draft.current.spell;
		if (a_after == Step::Choose || a_after == Step::Name) {
			if (a_after == Step::Choose && g_draft.picks.empty()) {
				Go(Step::Name);
				return;
			}
			if (MagnitudeApplies(spell)) {
				Go(Step::Magnitude);
				return;
			}
			a_after = Step::Magnitude;
		}
		if (a_after == Step::Magnitude) {
			if (DurationApplies(spell)) {
				Go(Step::Duration);
				return;
			}
		}
		// Commit the spell to the draft.
		g_draft.picks.push_back(g_draft.current);
		Go(g_draft.picks.size() >= kMaxSpells ? Step::Review : Step::AddMore);
	}

	void Back()
	{
		if (g_draft.history.empty()) {
			Cancel();
			return;
		}
		const Step leaving = g_draft.step;
		const Step previous = g_draft.history.back();
		g_draft.history.pop_back();
		// Arriving at the add-more or review step committed the current spell, unless we came through add-more.
		if ((leaving == Step::AddMore || leaving == Step::Review) && previous != Step::AddMore && !g_draft.picks.empty()) {
			g_draft.current = g_draft.picks.back();
			g_draft.picks.pop_back();
		}
		g_draft.step = previous;
		if (previous == Step::Choose) {
			g_draft.school = -1;
			g_draft.spellPage = 0;
		}
		ShowStep(previous);
	}

	std::vector<RE::SpellItem*> Candidates()
	{
		auto all = KnownSpells();
		if (g_draft.picks.empty()) {
			return all;
		}
		const auto* base = g_draft.picks.front().spell;
		std::vector<RE::SpellItem*> filtered;
		for (auto* spell : all) {
			const bool taken = std::ranges::any_of(g_draft.picks, [spell](const Pick& a_pick) { return a_pick.spell == spell; });
			if (!taken && spell->GetCastingType() == base->GetCastingType() && spell->GetDelivery() == base->GetDelivery()) {
				filtered.push_back(spell);
			}
		}
		return filtered;
	}

	// Schools, in the order the magic menu lists them. Anything else goes under "Other".
	int SchoolOf(const RE::SpellItem* a_spell)
	{
		for (const auto* effect : a_spell->effects) {
			if (!EffectIsVisible(effect)) {
				continue;
			}
			switch (effect->baseEffect->GetMagickSkill()) {
			case RE::ActorValue::kAlteration:
				return 0;
			case RE::ActorValue::kConjuration:
				return 1;
			case RE::ActorValue::kDestruction:
				return 2;
			case RE::ActorValue::kIllusion:
				return 3;
			case RE::ActorValue::kRestoration:
				return 4;
			default:
				return 5;
			}
		}
		return 5;
	}

	constexpr const char* kSchoolNames[] = { "Alteration", "Conjuration", "Destruction", "Illusion", "Restoration", "Other" };
	constexpr int         kSpellsPerPage = 7;

	void ShowChoose()
	{
		g_draft.candidates = Candidates();
		const bool canGoBack = !g_draft.history.empty();
		if (g_draft.candidates.empty()) {
			std::vector<std::string> buttons;
			if (canGoBack) {
				buttons.push_back("Back");
			}
			buttons.push_back("Cancel");
			ShowBox("No known spell can be used here.\nAdded spells must share the first spell's casting type and delivery.",
				buttons, [canGoBack](int a_button) {
					if (canGoBack && a_button == 0) {
						Back();
					} else {
						Cancel();
					}
				});
			return;
		}

		// Only schools the player has spells in are listed.
		int counts[6] = {};
		for (const auto* spell : g_draft.candidates) {
			++counts[SchoolOf(spell)];
		}
		std::vector<int> schools;
		for (int i = 0; i < 6; ++i) {
			if (counts[i] > 0) {
				schools.push_back(i);
			}
		}
		if (g_draft.school == -1 && schools.size() == 1) {
			g_draft.school = schools.front();
		}
		const std::string intro = g_draft.picks.empty() ? "Choose a spell to craft from" : "Choose a spell to add";

		// Step A: pick a school.
		if (g_draft.school == -1) {
			std::vector<std::string> buttons;
			for (const int school : schools) {
				buttons.push_back(std::format("{} ({})", kSchoolNames[school], counts[school]));
			}
			buttons.push_back("Cancel");
			const auto schoolCount = schools.size();
			if (canGoBack) {
				buttons.push_back("Back");
			}
			ShowBox(intro + ": choose a school", buttons, [schools, schoolCount](int a_button) {
				if (a_button >= 0 && static_cast<std::size_t>(a_button) < schoolCount) {
					g_draft.school = schools[a_button];
					g_draft.spellPage = 0;
					ShowChoose();
				} else if (static_cast<std::size_t>(a_button) == schoolCount + 1) {
					Back();
				} else {
					Cancel();
				}
			});
			return;
		}

		// Step B: pick a spell from that school.
		std::vector<RE::SpellItem*> inSchool;
		for (auto* spell : g_draft.candidates) {
			if (SchoolOf(spell) == g_draft.school) {
				inSchool.push_back(spell);
			}
		}
		const int pages = (std::max)(1, (static_cast<int>(inSchool.size()) + kSpellsPerPage - 1) / kSpellsPerPage);
		g_draft.spellPage = (std::min)(g_draft.spellPage, pages - 1);
		const int start = g_draft.spellPage * kSpellsPerPage;
		const int end = (std::min)(static_cast<int>(inSchool.size()), start + kSpellsPerPage);

		auto* const              player = RE::PlayerCharacter::GetSingleton();
		std::vector<std::string> buttons;
		std::vector<RE::SpellItem*> shown;
		for (int i = start; i < end; ++i) {
			shown.push_back(inSchool[i]);
			buttons.push_back(std::format("{}  ({})", inSchool[i]->GetName(),
				static_cast<int>(std::lround(inSchool[i]->CalculateMagickaCost(player)))));
		}
		const int  spellButtons = static_cast<int>(shown.size());
		const bool multiplePages = pages > 1;
		if (multiplePages) {
			buttons.push_back(std::format("More spells (page {} of {})", g_draft.spellPage + 1, pages));
		}
		buttons.push_back("Back");
		buttons.push_back("Cancel");

		ShowBox(std::format("{}: {}\nThe number after each spell is its magicka cost.", intro, kSchoolNames[g_draft.school]),
			buttons, [shown, spellButtons, multiplePages, pages, schoolCount = schools.size(), canGoBack](int a_button) {
				if (a_button >= 0 && a_button < spellButtons) {
					g_draft.current = Pick{ shown[a_button], 100, 100 };
					g_draft.school = -1;
					g_draft.spellPage = 0;
					Advance(Step::Choose);
					return;
				}
				int next = spellButtons;
				if (multiplePages && a_button == next) {
					g_draft.spellPage = (g_draft.spellPage + 1) % pages;
					ShowChoose();
					return;
				}
				if (multiplePages) {
					++next;
				}
				if (a_button == next) {  // Back
					if (schoolCount > 1) {
						g_draft.school = -1;
						g_draft.spellPage = 0;
						ShowChoose();
					} else if (canGoBack) {
						Back();
					} else {
						Cancel();
					}
				} else {
					Cancel();
				}
			});
	}

	void ShowName()
	{
		// Typed names arrive in the next build. Until then a temporary test name is used.
		if (g_draft.name.empty()) {
			g_draft.name = std::format("Spellwright Test Spell {}", Recipes().size() + 1);
		}
		const std::string body = std::format(
			"Name the new spell\n\n(Typed names arrive in the next build. This build uses the test name '{}'.)\n\nBase spell: {}",
			g_draft.name, g_draft.current.spell->GetName());
		ShowBox(body, { "Use this name", "Back", "Cancel" }, [](int a_button) {
			if (a_button == 0) {
				Advance(Step::Name);
			} else if (a_button == 1) {
				Back();
			} else {
				Cancel();
			}
		});
	}

	// Cost of the draft if the current spell used this percentage for magnitude or duration.
	std::string CostAt(bool a_magnitude, int a_pct)
	{
		const Pick saved = g_draft.current;
		(a_magnitude ? g_draft.current.magnitudePct : g_draft.current.durationPct) = a_pct;
		const auto recipe = MakeRecipe(g_draft, 0, true);
		g_draft.current = saved;
		Price price;
		if (recipe.effects.empty() || !PriceRecipe(recipe, price)) {
			return "?";
		}
		return std::format("{}", static_cast<int>(std::lround(price.curved)));
	}

	// One click picks a value. Two pages of six values keep the box short enough to fit the screen.
	constexpr int kValuesPerPage = 6;

	void ShowTweak(bool a_magnitude)
	{
		auto&       pick = g_draft.current;
		const int   current = a_magnitude ? pick.magnitudePct : pick.durationPct;
		const int   pageStart = kPctMin + g_draft.page * kValuesPerPage * kPctStep;
		std::string body = a_magnitude ? "Choose the magnitude" : "Choose the duration";
		body += std::format(" (now {}%)\n\n{}{}\n\n{}\nEach button shows its percent of the base spell and the cost it gives.",
			current, pick.spell->GetName(), SpellEffectLines(pick), CostText(true));

		std::vector<std::string> buttons;
		for (int i = 0; i < kValuesPerPage; ++i) {
			const int pct = pageStart + i * kPctStep;
			buttons.push_back(std::format("{}%  (cost {}){}", pct, CostAt(a_magnitude, pct), pct == current ? "  <" : ""));
		}
		buttons.push_back(g_draft.page == 0 ? "Higher values (175% to 300%)" : "Lower values (25% to 150%)");
		buttons.push_back("Back");
		buttons.push_back("Cancel");

		ShowBox(body, buttons, [a_magnitude, pageStart](int a_button) {
			if (a_button >= 0 && a_button < kValuesPerPage) {
				(a_magnitude ? g_draft.current.magnitudePct : g_draft.current.durationPct) = pageStart + a_button * kPctStep;
				g_draft.page = 0;
				Advance(a_magnitude ? Step::Magnitude : Step::Duration);
			} else if (a_button == kValuesPerPage) {
				g_draft.page = 1 - g_draft.page;
				ShowTweak(a_magnitude);
			} else if (a_button == kValuesPerPage + 1) {
				g_draft.page = 0;
				Back();
			} else {
				g_draft.page = 0;
				Cancel();
			}
		});
	}

	void ShowAddMore()
	{
		std::string body = std::format("Add another spell to '{}'?\n\nSpells so far ({} of {}):", g_draft.name, g_draft.picks.size(), kMaxSpells);
		for (const auto& pick : g_draft.picks) {
			body += std::format("\n{}{}", pick.spell->GetName(), SpellEffectLines(pick));
		}
		body += "\n\n" + CostText(false);
		ShowBox(body, { "Yes, add another spell", "No, review the spell", "Back", "Cancel" }, [](int a_button) {
			if (a_button == 0) {
				g_draft.current = Pick{};
				g_draft.cursor = 0;
				Go(Step::Choose);
			} else if (a_button == 1) {
				Go(Step::Review);
			} else if (a_button == 2) {
				Back();
			} else {
				Cancel();
			}
		});
	}

	void Finish()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			Cancel();
			return;
		}
		std::uint32_t slotIndex = kSlotCount;
		for (std::uint32_t i = 0; i < kSlotCount; ++i) {
			const bool used = std::ranges::any_of(Recipes(), [i](const Recipe& a_recipe) { return a_recipe.slot == i; });
			if (!used) {
				slotIndex = i;
				break;
			}
		}
		if (slotIndex == kSlotCount) {
			Notify("Spellwright: all 128 custom spell slots are in use.");
			Cancel();
			return;
		}

		auto recipe = MakeRecipe(g_draft, slotIndex, false);
		if (recipe.effects.empty() || !BuildSlot(recipe)) {
			Notify("Spellwright: that spell could not be created. See Spellwright.log.");
			Cancel();
			return;
		}
		auto* slot = GetSlot(slotIndex);
		const std::string name = recipe.name;
		Recipes().push_back(std::move(recipe));
		if (slot) {
			player->AddSpell(slot);
		}
		Notify(std::format("Spellwright: created '{}'.", name));
		logger::info("Created '{}' in slot {}.", name, slotIndex);
		g_draft = Draft{};
	}

	void ShowReview()
	{
		const auto recipe = MakeRecipe(g_draft, 0, false);
		std::string body = std::format("Review: {}\n\n{}, {}", g_draft.name,
			CastingText(g_draft.picks.front().spell->GetCastingType()), DeliveryText(g_draft.picks.front().spell->GetDelivery()));
		for (const auto& pick : g_draft.picks) {
			body += std::format("\n\nFrom {} ({}% magnitude, {}% duration):{}", pick.spell->GetName(),
				pick.magnitudePct, pick.durationPct, SpellEffectLines(pick));
		}
		body += "\n\n" + CostText(false);
		ShowBox(body, { "Confirm", "Back", "Cancel" }, [](int a_button) {
			if (a_button == 0) {
				Finish();
			} else if (a_button == 1) {
				Back();
			} else {
				Cancel();
			}
		});
	}

	void ShowStep(Step a_step)
	{
		switch (a_step) {
		case Step::Choose:
			ShowChoose();
			break;
		case Step::Name:
			ShowName();
			break;
		case Step::Magnitude:
			ShowTweak(true);
			break;
		case Step::Duration:
			ShowTweak(false);
			break;
		case Step::AddMore:
			ShowAddMore();
			break;
		case Step::Review:
			ShowReview();
			break;
		}
	}

	// ----- Opening the Grimoire -----------------------------------------------------------------------

	RE::TESObjectBOOK* GetGrimoire()
	{
		auto* dataHandler = RE::TESDataHandler::GetSingleton();
		return dataHandler ? dataHandler->LookupForm<RE::TESObjectBOOK>(kGrimoireLocalID, kPluginName) : nullptr;
	}

	bool CarriesGrimoire()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* book = GetGrimoire();
		if (!player || !book) {
			return false;
		}
		const auto counts = player->GetInventoryCounts();
		const auto it = counts.find(book);
		return it != counts.end() && it->second > 0;
	}

	void StartFlow()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return;
		}
		if (player->IsInCombat()) {
			Notify("Spellwright: the Grimoire will not open in combat.");
			return;
		}
		if (auto* ui = RE::UI::GetSingleton(); ui && ui->IsMenuOpen(RE::MessageBoxMenu::MENU_NAME)) {
			return;  // a flow is already on screen
		}
		g_draft = Draft{};
		logger::info("Crafting started.");
		ShowChoose();
	}

	// Runs a function on the game's main thread, a moment later.
	void RunSoon(std::function<void()> a_function)
	{
		if (const auto* tasks = SKSE::GetTaskInterface()) {
			tasks->AddTask(std::move(a_function));
		} else {
			a_function();
		}
	}

	class InputSink : public RE::BSTEventSink<RE::InputEvent*>
	{
	public:
		static InputSink* GetSingleton()
		{
			static InputSink singleton;
			return &singleton;
		}

		RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_event, RE::BSTEventSource<RE::InputEvent*>*) override
		{
			if (!a_event) {
				return RE::BSEventNotifyControl::kContinue;
			}
			for (auto* event = *a_event; event; event = event->next) {
				if (event->GetEventType() != RE::INPUT_EVENT_TYPE::kButton || event->GetDevice() != RE::INPUT_DEVICE::kKeyboard) {
					continue;
				}
				const auto* button = event->AsButtonEvent();
				if (!button || !button->IsDown() || button->GetIDCode() != g_hotkey) {
					continue;
				}
				auto* ui = RE::UI::GetSingleton();
				if (!ui || ui->GameIsPaused() || !CarriesGrimoire()) {
					continue;
				}
				RunSoon([]() { StartFlow(); });
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	class MenuSink : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		static MenuSink* GetSingleton()
		{
			static MenuSink singleton;
			return &singleton;
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
		{
			if (!a_event || std::string_view(a_event->menuName.c_str()) != RE::BookMenu::MENU_NAME) {
				return RE::BSEventNotifyControl::kContinue;
			}
			if (a_event->opening) {
				readingGrimoire = RE::BookMenu::GetTargetForm() == GetGrimoire() && GetGrimoire() != nullptr;
			} else if (readingGrimoire) {
				readingGrimoire = false;
				RunSoon([]() { StartFlow(); });
			}
			return RE::BSEventNotifyControl::kContinue;
		}

	private:
		bool readingGrimoire{ false };
	};

	// ----- Setup and load -----------------------------------------------------------------------------

	void RunDataChecks()
	{
		auto* dataHandler = RE::TESDataHandler::GetSingleton();
		if (!dataHandler) {
			logger::error("Data check FAILED: TESDataHandler singleton is null.");
			return;
		}
		logger::info("Data check: {} spell records are loaded.", dataHandler->GetFormArray<RE::SpellItem>().size());

		const auto slots = CountSlots();
		if (slots == kSlotCount) {
			logger::info("Slot pool OK: found all {} slots in {}.", slots, kPluginName);
		} else {
			logger::error("Slot pool PROBLEM: found {} of {} slots. Is {} installed and enabled?", slots, kSlotCount, kPluginName);
		}
		logger::info("Grimoire book {}.", GetGrimoire() ? "found" : "NOT found");
	}

	// Runs after every successful load of a save.
	void OnPostLoadGame()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player || !player->GetParentCell()) {
			logger::warn("Post-load: the player is not ready, so nothing was changed.");
			return;
		}
		g_draft = Draft{};

		// A slot with no recipe must not stay on the player. This covers a missing co-save, an
		// old-format recipe, and a custom spell whose sources were uninstalled.
		auto& recipes = Recipes();
		for (std::uint32_t i = 0; i < kSlotCount; ++i) {
			auto* slot = GetSlot(i);
			if (!slot || !player->HasSpell(slot)) {
				continue;
			}
			const bool hasRecipe = std::ranges::any_of(recipes, [i](const Recipe& a_recipe) { return a_recipe.slot == i; });
			if (!hasRecipe) {
				player->RemoveSpell(slot);
				logger::info("Post-load: removed slot {} from the player because it has no recipe.", i);
			}
		}

		// Make sure the player has every custom spell that has a recipe.
		for (const auto& recipe : recipes) {
			auto* slot = GetSlot(recipe.slot);
			if (slot && !player->HasSpell(slot)) {
				player->AddSpell(slot);
				logger::info("Post-load: gave the player '{}' (slot {}).", recipe.name, recipe.slot);
			}
		}
		logger::info("Post-load: {} custom spell(s) in this save.", recipes.size());
	}

	void OnSKSEMessage(SKSE::MessagingInterface::Message* a_message)
	{
		if (!a_message) {
			return;
		}
		switch (a_message->type) {
		case SKSE::MessagingInterface::kDataLoaded:
			logger::info("Skyrim finished loading data (kDataLoaded).");
			RunDataChecks();
			LoadSettings();
			SetDataReady();
			if (auto* ui = RE::UI::GetSingleton()) {
				ui->AddEventSink<RE::MenuOpenCloseEvent>(MenuSink::GetSingleton());
			}
			if (auto* input = RE::BSInputDeviceManager::GetSingleton()) {
				input->AddEventSink(InputSink::GetSingleton());
			}
			logger::info("Book and hotkey listeners registered.");
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
			logger::info("A save finished loading (kPostLoadGame).");
			OnPostLoadGame();
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	// Sets up the log file: Documents/My Games/<Skyrim>/SKSE/<plugin name>.log
	SKSE::Init(a_skse);

	logger::info("Spellwright stage 3b (build 5e) loaded.");
	logger::info("Skyrim runtime version: {}", a_skse->RuntimeVersion().string("."));
	logger::info("SKSE version: 0x{:08X}", a_skse->SKSEVersion());

	const auto* messaging = SKSE::GetMessagingInterface();
	if (!messaging || !messaging->RegisterListener(OnSKSEMessage)) {
		logger::error("Could not register the SKSE message listener.");
		return false;
	}

	Spellwright::RegisterSerialization();
	logger::info("Message listener and save-game callbacks registered.");
	return true;
}
