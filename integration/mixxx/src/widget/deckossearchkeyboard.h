#pragma once

class WSearchLineEdit;

// Attach the touch editor to Deck OS's existing search widget after library bind.
// Reuses native text editing and debounce/history; does not synthesize DJ keys.
void configureDeckOSSearch(WSearchLineEdit* search);
