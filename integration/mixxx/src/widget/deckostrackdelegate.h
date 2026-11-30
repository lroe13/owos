#pragma once

class Library;
class WLibrary;

// Presentation and selection-derived action availability; retain native loading.
// Publishes read-only [DeckOS] browser_preview_ready/browser_load_left_ready/
// browser_load_right_ready controls, initialized false and owned by the widget.
// Call after binding the named Deck OS BrowserLibrary widget.
void configureDeckOSLibrary(WLibrary* widget, Library* library);
