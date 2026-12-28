# chess-engine

## Play against it

Install the dependencies.

Ubuntu/Debian:

    sudo apt install g++ make xboard polyglot

macOS (with [Homebrew](https://brew.sh)):

    xcode-select --install
    brew install --cask xquartz
    brew install xboard polyglot

Log out and back in after installing XQuartz.

Then:

    make play

The engine speaks UCI, so you can also run `make release` and add the
`chess-engine` binary to any UCI chess GUI.
