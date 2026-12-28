# Built-in bang catalog

Source: [Kagi Bangs](https://github.com/kagisearch/bangs), revision
`fb82baa053d5818738fbf07154a9d749e25a5cc7`, under the MIT license (included here).
The browser resolves the resulting data locally; it never downloads the
catalog or sends a recognized bang query to the default search engine.
Regenerate with:

```sh
python3 Meta/Bangs/generate.py /path/to/kagi-bangs/data/bangs.json
```

Only fixed-host HTTP(S) URLs are imported. Entries requiring Kagi-specific
regex or formatting flags are omitted. A few additional popular aliases are
defined by the generator. No Helium source code is included.
