# Deltacoin Core v1.1.11

Deltacoin Core v1.1.11 improves synchronization feedback and staking history,
adds an optional dark theme and Overview privacy controls, and prepares optional
current-price estimates for a verified DECO listing.

## Release Summary

| | v1.1.11 |
| --- | --- |
| Update type | Wallet display and usability maintenance |
| Protocol | `70016` |
| Network compatibility | Compatible with v1.1.10 |
| Reindex required | No |
| Wallet migration required | No |
| Consensus changes | None |

## What Changed

- Synchronization shows block and header progress, measured download speed, and
  time estimates when enough information is available. Waiting states are
  explicit, and peer status refreshes as connections change.
- An optional dark theme includes the startup splash and synchronization overlay,
  with a matching Windows title bar where supported. Navigation buttons retain
  consistent spacing. Theme changes take effect after a normal restart.
- Staking history shows the owned reward destination instead of repeating
  `Proof of Stake` in the address column. Repeated destinations are deduplicated;
  multiple destinations and unsupported scripts are identified explicitly.
- The existing `333 DECO` reward display, staking-balance presentation, and
  generated-output maturity rules are preserved.
- Optional market estimates stay hidden until a supported listing is verified
  as this Deltacoin project and a fresh quote is available. Quiet listing checks
  can be disabled in Settings; unrelated coins with similar names are rejected.
- When pricing becomes available, Overview can show the coin price and wallet
  total. Recent transactions and the Transactions page can show a smaller estimate
  after the coin amount and ticker. Transaction details explain the quote time
  and that estimates use the current price, not a historical price. Staking
  estimates cover the reward only, excluding returned principal.
- Supported display currencies are USD, GBP, EUR, CAD, AUD, JPY, INR, and BRL;
  currency changes take effect after a restart. Still-fresh cached quotes are
  identified as cached, and expired quotes disappear. Narrow transaction rows
  prioritize coin amounts. Coin sorting, copying, and CSV exports remain unchanged.
- The Overview privacy toggle hides balances and recent activity, and suppresses
  inline cash estimates. Its choice is remembered across restarts and shared
  across open wallet overviews. Coin amounts on other pages, transaction details,
  and notifications remain visible.
- The Linux x86_64 package now includes the Qt desktop wallet alongside the
  command-line tools. It targets Ubuntu 22.04-compatible systems with glibc 2.35
  and Qt5 shared libraries; see the included `README-LINUX.txt`.

This update does not change staking eligibility, the `333 DECO` staking reward,
generated-output maturity, block validation, protocol behavior, or network
consensus.

## Upgrade

1. Close the previous Deltacoin Core wallet cleanly.
2. Keep a secure backup of `wallet.dat`.
3. Replace the previous application files with the v1.1.11 package for your
   platform.
4. Start Deltacoin Core normally.

No reindex or wallet migration is required. Do not replace or delete your
existing `wallet.dat`.

## Verify Downloads

Compare downloaded packages with `SHA256SUMS.txt` from the same GitHub release
before installing or distributing them.

The branding archive contains its own `SHA256SUMS.txt` for verifying individual
artwork files.

## Acknowledgements

- Special thanks to Elmo40 for longstanding support of Deltacoin and for
  reporting the staking-balance display issue.
- Special thanks to LuckyDogPool for continued network and pool support.
