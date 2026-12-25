<!-- Author : Dmytro Shytyi , date 20:12:2026 -->

[Українська](README.uk.md) · [Français](README.md) · **English**

# uklean

uklean turns Ukrainian statements into Lean 4 code. The C17 compiler uses the VESUM dictionary to identify words and their relationships. Lean checks what follows from the resulting model. Check that the model captures what you meant.

Author — Dmytro Shytyi

## The Arithmetic of Dusk

<a href="https://github.com/dmytroshytyi/uklean"><img src="demo/ArithmetiqueDuSoir.svg#en" width="100%" alt="One window lights up, then three more, then five, then seven… All hundred stay lit. The eye singles out one."></a>

[Read the poem stanza by stanza and explore the Lean 4 proofs](https://raw.githack.com/dmytroshytyi/uklean/main/demo/ArithmetiqueDuSoir.html#en)

## [Open the workshop](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Atelier.html)

If raw.githack.com shows a notice, click **Open the page**. Enter your own Ukrainian text or paste this example.

> В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?

Olena receives 5 apples and now has **17**. Replace the second sentence with `Олена віддала Оксані 5 яблук.` The endings of the names reverse the roles. This time Olena gives away 5 apples and has **7** left.

The workshop generates code in your browser. To check it online, select “Run in Lean Playground”.

## Run offline on Linux x86-64

Download `uklean-linux-x86_64` from [GitHub Releases](https://github.com/dmytroshytyi/uklean/releases/latest). Compare the output of `sha256sum uklean-linux-x86_64` with the published checksum. Allow 2 GiB for the cache.

```sh
chmod +x uklean-linux-x86_64
./uklean-linux-x86_64 atelier
```

Open the [local workshop](http://127.0.0.1:8765/). Lean checks the code on your machine. Press Ctrl+C to stop the server.

## Build from source

On Ubuntu 24.04 x86-64, allow 6 GB of free space and install the packages `build-essential git python3 libssl-dev curl bzip2 zstd`.

```sh
git clone --recurse-submodules=tiers/dict_uk --shallow-submodules https://github.com/dmytroshytyi/uklean.git
cd uklean
sh scripts/lean.sh
export PATH="$PWD/build/lean-4.37.1-linux/bin:$PATH"
make vesum
make
make test-don
```

`make test-don` checks the answer **17** and confirms that uklean rejects an altered proof. Run `make atelier` to start the local workshop from source.

## Explore further

- [Workshop examples](docs/atelier.md) · [Custom rules](docs/relations.md)
- [Command line and Linux service](docs/distribution.md) · [Architecture](docs/architecture.md) · [Tests](docs/validation.md) (guides in French)

The original code and documentation use the [Apache-2.0 licence](LICENSE). [VESUM data](docs/vesum.md) is licensed separately under **CC BY-NC-SA 4.0**. See [attribution notices](NOTICE) and [third-party licences](docs/dependances.md).
