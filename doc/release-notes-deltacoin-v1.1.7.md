# Deltacoin Core v1.1.7

Deltacoin Core v1.1.7 improves wallet staking behavior, makes staking rewards
clearer in transaction history, and brings the desktop wallet and repository
in line with the current Deltacoin identity.

## Release Summary

| | v1.1.7 |
| --- | --- |
| Update type | Wallet staking and branding maintenance |
| Protocol | `70016` |
| Network compatibility | Compatible with v1.1.6 |
| Reindex required | No |
| Wallet migration required | No |
| Consensus changes | None |

## What Changed

- Coinstake returns of `20,000 DECO` or more are split into two balanced wallet
  outputs by default, making large staking balances easier to spend over time.
- The local `stakesplitthreshold` wallet setting controls the split threshold.
  Set it to `0` to disable automatic splitting.
- Proof-of-stake transactions appear as **Staked** in transaction history and
  show the net `333 DECO` reward instead of presenting returned principal as a
  new receipt.
- Staking rewards use the existing pickaxe transaction artwork.
- Desktop application, taskbar, installer, package, and repository artwork now
  use the current Deltacoin identity.
- Release downloads include a checksummed branding pack with transparent avatar
  and emblem sizes for exchanges, mining pools, bots, and community services.
- Regression coverage now includes stake splitting and staking reward
  presentation.

The split threshold is local wallet policy. It does not alter whether a
coinstake is valid on the Deltacoin network.

## Upgrade

1. Close the previous Deltacoin Core wallet cleanly.
2. Keep a secure backup of `wallet.dat`.
3. Replace the previous application files with the v1.1.7 package for your
   platform.
4. Start Deltacoin Core normally.

No reindex or wallet migration is required. This release does not change
consensus rules, proof-of-work or proof-of-stake rewards, addresses, wallet
files, or protocol version `70016`.

## Verify Downloads

Compare downloaded packages with `SHA256SUMS.txt` from the same GitHub release
before installing or distributing them.

The branding archive contains its own `SHA256SUMS.txt` for verifying individual
artwork files.

## Acknowledgements

- Special thanks to Elmo40 for longstanding support of Deltacoin.
- Special thanks to LuckyDogPool for continued network and pool support.
