# Changelog

## 1.x-1.0.0-beta1 (2026-11-27)

Git tag: `1.x-1.0.0-beta1`.

First release.

### Added
- Pause the store between a start and end time (site time zone), or open-ended.
- Add to cart refused while paused; Add to cart and Buy it now buttons replaced by a message (optional).
- Cart, checkout and checkout review redirect to a chosen page. Checkout completion and payment gateway callbacks are never blocked.
- Checkout and review forms refuse to submit while paused, whatever route serves them.
- Settings page explains timing against cron and shows when cron last ran.
- *Also close these pages*: extra paths (wildcards, aliases) redirected while paused, e.g. a products listing and product pages.
- Shopping cart block hidden while paused (optional).
- *Store pause notice* block with a formatted, token-enabled banner message.
- Advance notice before the pause, and a reopening message near its end, each with its own start time and message.
- Tokens `[store-pause:start]`, `[store-pause:end]` (chainable date formats) and `[store-pause:countdown]`, a live countdown that stays right on cached pages.
- Repeat every year, for seasonal stores; windows may cross New Year.
- *Bypass store pause* permission, for testing the live store during a pause.
- Page cache cleared when the store opens or closes (cron or the next uncached page) and when settings are saved.
- Settings in config (`uc_store_pause.settings`).
- SimpleTest coverage.
