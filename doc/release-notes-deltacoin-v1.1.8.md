# Deltacoin Core v1.1.8

Deltacoin Core v1.1.8 improves the clarity and consistency of staking entries
in the desktop wallet.

## Release Summary

| | v1.1.8 |
| --- | --- |
| Update type | Wallet transaction display maintenance |
| Protocol | `70016` |
| Network compatibility | Compatible with v1.1.7 |
| Reindex required | No |
| Wallet migration required | No |
| Consensus changes | None |

## What Changed

- Proof-of-stake entries no longer show the watch-only eye unless a watch-only
  address is actually involved.
- New staking entries now remain visibly immature until the existing 20-block
  consensus maturity period has cleared, then receive the confirmed checkmark.
- Transaction details and transaction-list status now use the same maturity
  state and remaining-block count for generated rewards.
- The displayed `333 DECO` staking amount remains the net proof-of-stake reward.
  Any transaction fees included in a staking block are added normally.
- Regression coverage now protects watch-only markers, staking reward amounts,
  and staking maturity states.

These changes affect wallet presentation only. They do not alter staking
eligibility, proof-of-stake validation, block rewards, or network consensus.

## Upgrade

1. Close the previous Deltacoin Core wallet cleanly.
2. Keep a secure backup of `wallet.dat`.
3. Replace the previous application files with the v1.1.8 package for your
   platform.
4. Start Deltacoin Core normally.

No reindex or wallet migration is required. This release does not change
addresses, wallet files, proof-of-work or proof-of-stake rules, or protocol
version `70016`.

## Verify Downloads

Compare downloaded packages with `SHA256SUMS.txt` from the same GitHub release
before installing or distributing them.

The branding archive contains its own `SHA256SUMS.txt` for verifying individual
artwork files.

## Acknowledgements

- Special thanks to Elmo40 for longstanding support of Deltacoin.
- Special thanks to LuckyDogPool for continued network and pool support.
