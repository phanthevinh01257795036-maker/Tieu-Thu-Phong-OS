#include "TieuThuPhongHomeActivity.h"

#if FREEINK_DEVICE_X4
#include <GfxRenderer.h>
#include <HalDisplay.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Utf8.h>

#include <algorithm>
#include <array>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "OpdsServerStore.h"
#include "RecentBooksStore.h"
#include "activities/ActivityManager.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "images/TieuThuPhongMark.h"

namespace fui = freeink::ui;

namespace {
// Keep the deck in /read so the reader's finished-book move leaves its path stable.
constexpr char TOCFL_BOOK_PATH[] = "/read/Tieu-Thu-Phong-TOCFL-B1.epub";
}  // namespace

TieuThuPhongHomeActivity::TieuThuPhongHomeActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                                   const HomeMenuItem initialItem, const bool cleanInitialRefresh)
    : UiListActivity("Home", renderer, mappedInput),
      initialItem(initialItem),
      cleanInitialRefresh(cleanInitialRefresh) {}

void TieuThuPhongHomeActivity::onEnter() {
  const auto& books = RECENT_BOOKS.getBooks();
  const auto recent = std::find_if(books.begin(), books.end(),
                                   [](const RecentBook& book) { return !RecentBooksStore::isMissing(book); });
  if (recent != books.end()) {
    recentPath = recent->path;
    const size_t bytes = std::min(TITLE_BYTES, recent->title.size());
    const int length = utf8SafeTruncateBuffer(recent->title.c_str(), static_cast<int>(bytes));
    std::copy_n(recent->title.data(), length, recentTitle.begin());
  }
  hasOpds = OPDS_STORE.hasServers();
  hasPlugins = SETTINGS.pluginsEnabled != 0;

  HomeRow row = HomeRow::Continue;
  switch (initialItem) {
    case HomeMenuItem::LIBRARY:
      row = HomeRow::Library;
      break;
    case HomeMenuItem::FILE_BROWSER:
      row = HomeRow::Utilities;
      break;
    case HomeMenuItem::OPDS_BROWSER:
      if (hasPlugins || hasOpds) utilitySelection = UtilityRow::Catalog;
      row = HomeRow::Utilities;
      break;
    case HomeMenuItem::FILE_TRANSFER:
      utilitySelection = UtilityRow::Transfer;
      row = HomeRow::Utilities;
      break;
    case HomeMenuItem::SETTINGS_MENU:
      row = HomeRow::Settings;
      break;
    case HomeMenuItem::NONE:
      break;
  }
  RenderLock lock(*this);
  listProps.rowProvider = &TieuThuPhongHomeActivity::provideRow;
  listProps.rowProviderCtx = this;
  listProps.action = ACTION_ROW;
  listProps.inputMask = fui::InputNone;
  listProps.rowGap = 0;
  listProps.rowStyles = fui::defaultListRowStyles();
  listProps.separatorPaint = fui::Paint::solid(fui::Color::Black);
  UiListActivity::onEnter();
  moveSelectionTo(static_cast<int>(row));
  initialized = true;
}

void TieuThuPhongHomeActivity::render(RenderLock&& lock) {
  if (!initialized) return;
  if (cleanInitialRefresh) {
    renderer.promoteNextRefresh(HalDisplay::HALF_REFRESH);
    cleanInitialRefresh = false;
  }
  UiListActivity::render(std::move(lock));
}

int TieuThuPhongHomeActivity::listCount() const {
  switch (page) {
    case Page::Home:
      return static_cast<int>(HomeRow::Count);
    case Page::Utilities:
      return (hasPlugins || hasOpds) ? 3 : 2;
    case Page::Language:
    case Page::Statistics:
      return 0;
  }
  return 0;
}

int TieuThuPhongHomeActivity::brandingHeight() const {
  return page == Page::Home ? UITheme::getContentArea(renderer).height / 5 : 0;
}

void TieuThuPhongHomeActivity::drawChrome() {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const auto area = UITheme::getContentArea(renderer);
  const int headerBottom = metrics.topPadding + metrics.headerHeight;
  const StrId title = [this] {
    switch (page) {
      case Page::Home:
        return StrId::STR_TTP_HOME;
      case Page::Utilities:
        return StrId::STR_TTP_UTILITIES;
      case Page::Language:
        return StrId::STR_TTP_LANGUAGE;
      case Page::Statistics:
        return StrId::STR_TTP_STATISTICS;
    }
    return StrId::STR_TTP_HOME;
  }();
  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, renderer.getScreenWidth(), metrics.headerHeight},
                 I18N.get(title), nullptr, false);

  if (page == Page::Home) {
    const auto& mark = tieu_thu_phong::MARK;
    const int branding = brandingHeight();
    const int fontHeight = renderer.getLineHeight(UI_12_FONT_ID);
    const int gap = metrics.verticalSpacing;
    const int logoHeight = std::clamp(branding - 2 * fontHeight - 2 * gap, 0, static_cast<int>(mark.height));
    const int blockHeight = logoHeight + gap + fontHeight;
    const int top = headerBottom + std::max(0, (branding - blockHeight) / 2);
    if (logoHeight > 0) {
      uiTarget.bitmap(fui::Rect{static_cast<int16_t>(area.x), static_cast<int16_t>(top),
                                static_cast<int16_t>(area.width), static_cast<int16_t>(logoHeight)},
                      mark, fui::BitmapMode::Contain);
    }
    const int textTop = top + logoHeight + gap;
    UITheme::drawCenteredWrappedText(renderer, Rect{area.x, textTop, area.width, headerBottom + branding - textTop},
                                     UI_12_FONT_ID, tr(STR_TTP_NAME), 2, true, EpdFontFamily::BOLD);
  } else if (listCount() == 0) {
    const int height = area.y + area.height - metrics.buttonHintsHeight - headerBottom;
    UITheme::drawCenteredWrappedText(
        renderer, Rect{area.x, headerBottom, area.width, height}, UI_12_FONT_ID,
        page == Page::Language ? tr(STR_TTP_TOCFL_BOOK_MISSING) : tr(STR_TTP_STATS_PLANNED), 3);
  }
}

void TieuThuPhongHomeActivity::buildScreen(UiScreen& screen) {
  if (listCount() == 0) return;

  const auto& metrics = UITheme::getInstance().getMetrics();
  screen.setContentMarginFromScreen(fui::Insets{
      static_cast<int16_t>(metrics.topPadding + metrics.headerHeight + brandingHeight() + metrics.verticalSpacing), 0,
      static_cast<int16_t>(metrics.buttonHintsHeight), 0});
  const int16_t sidePadding = screen.body().width / 16;
  screen.insetContent(fui::Insets{0, sidePadding, 0, sidePadding});

  const int count = listCount();
  listProps.count = static_cast<uint16_t>(count);
  listProps.rowHeight = static_cast<int16_t>(screen.body().height / (count + 2));
  listProps.labelText = screen.theme().bodyText;
  listProps.labelText.maxLines = 1;
  listProps.subtitleText = screen.theme().smallText;
  listProps.subtitleText.maxLines = 1;
  syncListViewport(screen, listProps);
  screen.list(listProps);
}

void TieuThuPhongHomeActivity::provideRow(void* context, const uint16_t index, fui::ListItem& item) {
  const auto& home = *static_cast<TieuThuPhongHomeActivity*>(context);
  static constexpr std::array homeLabels = {StrId::STR_CONTINUE_READING, StrId::STR_LIBRARY,
                                            StrId::STR_TTP_LANGUAGE,     StrId::STR_TTP_UTILITIES,
                                            StrId::STR_TTP_STATISTICS,   StrId::STR_SETTINGS_TITLE};
  const std::array utilityLabels = {StrId::STR_BROWSE_FILES, StrId::STR_FILE_TRANSFER,
                                    home.hasPlugins ? StrId::STR_PLUGINS : StrId::STR_OPDS_BROWSER};
  item.label = I18N.get(home.page == Page::Home ? homeLabels[index] : utilityLabels[index]);
  item.actionValue = static_cast<int16_t>(index);
  if (home.page == Page::Home && index == static_cast<int>(HomeRow::Continue)) {
    if (home.recentPath.empty()) {
      item.subtitle = tr(STR_NO_OPEN_BOOK);
    } else {
      item.subtitle = home.recentTitle[0] ? home.recentTitle.data() : tr(STR_LIBRARY_UNKNOWN_TITLE);
    }
    item.bold = true;
  }
}

void TieuThuPhongHomeActivity::showPage(const Page nextPage, const int selection) {
  {
    RenderLock lock(*this);
    page = nextPage;
    closeRouting();
    activeNav().reset();
    activeNav().requestSelection(selection);
  }
  requestUpdate();
}

void TieuThuPhongHomeActivity::openRecentBook() {
  if (!recentPath.empty() && Storage.exists(recentPath.c_str())) {
    activityManager.goToReader(recentPath);
    return;
  }
  activityManager.goToLibrary();
}

void TieuThuPhongHomeActivity::activateIndex(const int index) {
  if (page == Page::Utilities) {
    switch (static_cast<UtilityRow>(index)) {
      case UtilityRow::Files:
        activityManager.goToFileBrowser();
        break;
      case UtilityRow::Transfer:
        activityManager.goToFileTransfer();
        break;
      case UtilityRow::Catalog:
        if (hasPlugins) {
          activityManager.goToPlugins(hasOpds);
        } else if (hasOpds) {
          activityManager.goToBrowser();
        }
        break;
    }
    return;
  }
  if (page != Page::Home) return;
  switch (static_cast<HomeRow>(index)) {
    case HomeRow::Continue:
      openRecentBook();
      break;
    case HomeRow::Library:
      activityManager.goToLibrary();
      break;
    case HomeRow::Language:
      if (Storage.exists(TOCFL_BOOK_PATH)) {
        activityManager.goToReader(TOCFL_BOOK_PATH);
      } else {
        showPage(Page::Language);
      }
      break;
    case HomeRow::Utilities:
      showPage(Page::Utilities, static_cast<int>(utilitySelection));
      break;
    case HomeRow::Statistics:
      showPage(Page::Statistics);
      break;
    case HomeRow::Settings:
      activityManager.goToSettings();
      break;
    case HomeRow::Count:
      break;
  }
}

void TieuThuPhongHomeActivity::onBackButton() {
  switch (page) {
    case Page::Home:
      if (!recentPath.empty()) openRecentBook();
      break;
    case Page::Utilities:
      utilitySelection = static_cast<UtilityRow>(activeNav().selected.load());
      showPage(Page::Home, static_cast<int>(HomeRow::Utilities));
      break;
    case Page::Language:
      showPage(Page::Home, static_cast<int>(HomeRow::Language));
      break;
    case Page::Statistics:
      showPage(Page::Home, static_cast<int>(HomeRow::Statistics));
      break;
  }
}

void TieuThuPhongHomeActivity::navigateButtons() {
  if (listCount() != 0) UiListActivity::navigateButtons();
}

void TieuThuPhongHomeActivity::drawFooter() {
  if (page == Page::Utilities) {
    UiListActivity::drawFooter();
    return;
  }
  const bool onHome = page == Page::Home;
  const char* back = onHome ? (recentPath.empty() ? "" : tr(STR_RESUME)) : tr(STR_BACK);
  const auto labels = mappedInput.mapLabels(back, onHome ? tr(STR_SELECT) : "", onHome ? tr(STR_DIR_UP) : "",
                                            onHome ? tr(STR_DIR_DOWN) : "");
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
}
#endif
