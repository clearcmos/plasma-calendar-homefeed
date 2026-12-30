# plasma-calendar-homefeed

Read `CLAUDE.md` first: it covers the plugin, the applet and what the tests cover.

## Code Review Rules

### The plugin runs inside plasmashell

- Treat a crash, a blocking network call or an unchecked feed value as P1, because it takes the whole desktop shell down with it.
- Rules about dates, spans, labels or document shape belong in `feedparser.cpp`, with a test.

### Dependency updates

- For a major update, or a minor one below 1.0, read the release notes of every version in between and check each place the project uses it.
- For an update to a GitHub Action, compare the inputs and outputs the files in `.github/` use with the new version, and check whether it needs another runner, Node version or token permission. Actions stay pinned to a full commit hash with the version in a comment.
- The coverage minimum may go up, never down.
