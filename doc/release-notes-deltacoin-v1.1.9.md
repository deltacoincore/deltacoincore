# Deltacoin Core v1.1.9

Deltacoin Core v1.1.9 is a wallet compatibility update for existing staking
wallets.

## Release Summary

| | v1.1.9 |
| --- | --- |
| Update type | Wallet compatibility maintenance |
| Protocol | `70016` |
| Network compatibility | Compatible with v1.1.8 |
| Reindex required | No |
| Wallet migration required | No |
| Consensus changes | None |

## What Changed

- Existing wallets can safely retain historical proof-of-stake entries that
  were later conflicted or replaced by the active chain.
- Those entries remain unavailable for spending and are shown as not accepted
  instead of causing the wallet to stop during startup or history rendering.
- Release checks now cover this legacy staking-history condition directly.
- Windows x64 and x86 packages receive architecture and executable startup
  checks before release packaging can complete.

This update does not change staking eligibility, the `333 DECO` staking reward,
generated-output maturity, block validation, or network consensus.

## Upgrade

1. Close the previous Deltacoin Core wallet cleanly.
2. Keep a secure backup of `wallet.dat`.
3. Replace the previous application files with the v1.1.9 package for your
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
  reporting the legacy-wallet startup issue.
- Special thanks to LuckyDogPool for continued network and pool support.
