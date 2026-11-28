<div align="center">
  <img src="doc/img/deltacoin-core.png" alt="Deltacoin Core" width="156">
  <h1>Deltacoin Core</h1>
  <p><strong>Open-source currency, built to move.</strong></p>
  <p>
    <a href="https://deltacoincore.com/">Website</a> &bull;
    <a href="https://github.com/deltacoincore/deltacoincore/releases/latest">Wallets</a> &bull;
    <a href="https://explorer.deltacoincore.com/">Explorer</a> &bull;
    <a href="https://discord.gg/wdDB7enqkJ">Discord</a>
  </p>
</div>

Deltacoin is an open-source peer-to-peer digital currency combining
proof-of-work mining, proof-of-stake participation, public wallets, and
transparent network tools. Deltacoin Core provides the full desktop wallet,
node, RPC interface, and command-line tools for the DECO network.

## Network at a Glance

| | Deltacoin mainnet |
| --- | --- |
| Ticker | `DECO` |
| Consensus | Hybrid PoW and PoS |
| PoS activation | Block `83,100` |
| Independent PoW/PoS difficulty | Block `85,000` |
| Target block time | 5 minutes |
| PoW block reward | `9,999 DECO` |
| PoS block reward | `333 DECO` |
| Minimum stake age | 24 hours |
| P2P port | `33604` |
| RPC port | `33603` |
| Protocol | `70016` |
| Current wallet | `v1.1.12` |
| License | MIT |

## Get Deltacoin Core

Official Windows and Linux packages are published on the
[releases page](https://github.com/deltacoincore/deltacoincore/releases/latest).
Release downloads include SHA-256 checksums so packages can be verified before
use.

Before upgrading, close the previous wallet cleanly and keep a secure backup
of `wallet.dat`. Official release notes describe any version-specific steps.

## Mining and Staking

Deltacoin uses scrypt proof of work alongside proof of stake. An encrypted
wallet must be unlocked for staking before it can create proof-of-stake
blocks. The wallet displays the net staking reward in transaction history,
shows temporarily locked staking funds separately from mined and pending funds,
and can split large coinstake returns into more practical wallet outputs.

The default split threshold is `20,000 DECO`. It can be changed locally with
`stakesplitthreshold`, or set to `0` to disable automatic splitting. This is a
wallet policy setting and does not change network consensus.

## Build from Source

Platform build instructions and dependency guidance are maintained in the
[`doc`](doc) and [`depends`](depends) directories. Tagged releases are the
recommended source points for production builds; the development branch may
contain work that has not yet shipped in an official wallet.

Useful references:

- [Unix build notes](doc/build-unix.md)
- [Windows build notes](doc/build-windows.md)
- [Contribution guide](CONTRIBUTING.md)

## Security and Support

Never share wallet private keys, seed material, passwords, or `wallet.dat`.
Use the [Deltacoin community](https://discord.gg/wdDB7enqkJ) for general
support and the
[issue tracker](https://github.com/deltacoincore/deltacoincore/issues) for
clear, reproducible software problems.

## License

Deltacoin Core is distributed under the MIT License. See [COPYING](COPYING)
for the complete license text.

## Wallet display and pricing

- Synchronization uses validated block counts, measured speed, bounded estimates,
  and explicit waiting states.
- Optional dark theme in Settings, applied on the next launch.
- Staked transaction rows show owned reward addresses, including split and
  multiple payouts. Existing reward and maturity accounting is preserved.
- Optional market estimates stay hidden until a supported DECO listing and a
  fresh price are verified. Quiet listing checks can be disabled in Settings.
- Supported display currencies are USD, GBP, EUR, CAD, AUD, JPY, INR, and BRL.
  Estimates use the current price, not the transaction-time price; staking
  estimates cover rewards only, excluding returned principal.
- Still-fresh cached quotes are marked cached. Pricing is hidden when a fresh
  quote is unavailable. Provider rate limits and `Retry-After` delays are respected.
- No wallet addresses or balances are sent to price providers. Market estimates
  can be disabled in Settings; display-currency changes take effect after restart.
- No changes to protocol, consensus, staking rewards, balances, or wallet data.

Linux x86_64 desktop packages include the Qt GUI and command-line tools. They
target Ubuntu22.04-compatible desktop systems (glibc2.35, Qt5); consult the bundled
README-LINUX.txt for runtime packages and launch instructions. They are not
universal AppImages or ARM builds. Existing wallet data does not need migration.

See the [latest release notes](https://github.com/deltacoincore/deltacoincore/releases/latest)
for maintenance changes and upgrade instructions.
