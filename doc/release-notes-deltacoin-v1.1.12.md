# Deltacoin Core v1.1.12

Deltacoin Core v1.1.12 is a small follow-up to v1.1.11 that improves how
optional market pricing responds when a price provider limits requests.

## Release Summary

| | v1.1.12 |
| --- | --- |
| Update type | Market pricing request maintenance |
| Network compatibility | Compatible with v1.1.11 |
| Reindex required | No |
| Wallet migration required | No |
| Consensus changes | None |

## What Changed

- Price requests respect HTTP 429 responses and the provider's `Retry-After`
  delay, including both seconds and date formats.
- Repeated rate limits increase the retry delay when the header is absent or
  invalid. Provider cooldowns are shared across open wallet overviews and
  remembered across restarts.
- Existing price freshness and identity checks are preserved. A still-fresh
  cached price is identified as cached; expired prices stay hidden.
- The display improvements from v1.1.11 remain included. This follow-up does
  not change accounts, balances, wallet files, or network consensus.

Staking rewards remain `333 DECO`; generated-output maturity rules are unchanged.

## Upgrade

1. Close the previous Deltacoin Core wallet cleanly.
2. Keep a secure backup of `wallet.dat`.
3. Replace the application files with the v1.1.12 package for your platform.
4. Start Deltacoin Core normally.

No reindex or wallet migration is required. Do not replace or delete your
existing `wallet.dat`.

## Verify Downloads

Compare downloaded packages with `SHA256SUMS.txt` from the same GitHub release
before installing or distributing them. The branding archive includes its own
`SHA256SUMS.txt`. Linux GUI runtime requirements are in `README-LINUX.txt`.
