# Deltacoin Core v1.1.10

Deltacoin Core v1.1.10 is a wallet display and staking-balance maintenance
update.

## Release Summary

| | v1.1.10 |
| --- | --- |
| Update type | Wallet display maintenance |
| Protocol | `70016` |
| Network compatibility | Compatible with v1.1.9 |
| Reindex required | No |
| Wallet migration required | No |
| Consensus changes | None |

## What Changed

- Proof-of-stake history consistently displays the earned `333 DECO` reward
  instead of showing the temporarily locked staking input as a negative amount.
- The Overview page now reports maturing proof-of-stake funds on a separate
  `Stake` line. These funds remain included in `Total` and return to
  `Available` after the existing 21-confirmation maturity period.
- `Immature` is reserved for newly mined proof-of-work funds, while ordinary
  unconfirmed transfers remain under `Pending`.
- `getwalletinfo` now includes `staked_balance` for temporarily locked staking
  funds.
- Release checks now reject missing staking-balance wiring, stale reward-row
  behavior, ambiguous maturity handling, and malformed Overview text.

This update does not change staking eligibility, the `333 DECO` staking reward,
generated-output maturity, block validation, protocol behavior, or network
consensus.

## Upgrade

1. Close the previous Deltacoin Core wallet cleanly.
2. Keep a secure backup of `wallet.dat`.
3. Replace the previous application files with the v1.1.10 package for your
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
