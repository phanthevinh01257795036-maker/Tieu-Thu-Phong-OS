#pragma once

#include <BoardConfig.h>

#if FREEINK_DEVICE_X4
#include <array>
#include <string>

#include "activities/UiListActivity.h"

class TieuThuPhongHomeActivity final : public UiListActivity {
 public:
  TieuThuPhongHomeActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, HomeMenuItem initialItem,
                           bool cleanInitialRefresh);

  void onEnter() override;
  void render(RenderLock&& lock) override;
  bool isHomeActivity() const override { return page == Page::Home; }

 protected:
  int listCount() const override;
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;
  void onBackButton() override;
  void navigateButtons() override;
  void drawChrome() override;
  void drawFooter() override;

 private:
  enum class Page { Home, Utilities, Language, Statistics };
  enum class HomeRow : int { Continue, Library, Language, Utilities, Statistics, Settings, Count };
  enum class UtilityRow : int { Files, Transfer, Catalog };

  void showPage(Page nextPage, int selection = 0);
  void openRecentBook();
  int brandingHeight() const;
  static void provideRow(void* context, uint16_t index, freeink::ui::ListItem& item);

  static constexpr size_t TITLE_BYTES = 128;

  const HomeMenuItem initialItem;
  bool cleanInitialRefresh;
  bool initialized = false;
  bool hasOpds = false;
  bool hasPlugins = false;
  Page page = Page::Home;
  UtilityRow utilitySelection = UtilityRow::Files;
  freeink::ui::ListProps listProps;
  std::string recentPath;
  std::array<char, TITLE_BYTES + 1> recentTitle{};
};
#endif
