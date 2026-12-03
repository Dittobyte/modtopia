# The Fan Translation Kit

Translate Pokopia's text into your language and share it as a Modtopia mod.

The mod you share holds **your words and nothing of the game's**: it is made of patches ([docs/patches.md](../docs/patches.md)), and
each player's game puts them together with the player's own copy of the game. That is Modtopia's legal line
([docs/legal-line.md](../docs/legal-line.md)).

State: seen in the game (2.0.1): a table translated with the kit showed in place of the game's English text. What has not been
checked is how a player switches the game to another of its languages: in our test the game stayed in English when the host's language
was set to Spanish. Until that is known, replace the language your players already play in.

## What you need

- Your own dump of the game, with Modtopia set up (Pokopia Native or Recompia).
- Python 3.9 or newer. Nothing to install.
- `translate.py` from this folder.

"Your game files" below is the folder that holds `LD_C0_R.BIN` and `LI_C0_R.IDX` from your dump, or the `RomFS.img` a Modtopia host
made from it.

## 1. Get the text

    python translate.py extract --game <your game files> --from en --out my-translation

`--from` is the language you translate from: `ja`, `en`, `fr`, `it`, `de`, `es`, `zh-hant`, `ko` or `zh-hans`. You get one file a table
in `my-translation/text` (271 tables, about 30,000 lines in 2.0.1).

**This folder holds the game's text. It is for you. Do not put it online.** Step 5 says how to work with others.

## 2. Translate

Open a file in a text editor or a spreadsheet (tab-separated). Each line is:

    line number <TAB> the game's text <TAB> your translation

Fill in the third column. Leave the first two alone.

- `\n` is a new line inside a text.
- Keep every `<...>` code of the game's text in yours, as it is: `<br>`, `<$voicel(1,7)>`, `<$pkkindsp;0(1)>`. They are the game's
  line breaks, voices, faces and names.
- `\e` in the third column means "this line is empty in my translation".

## 3. See how far you are

    python translate.py check my-translation

It lists the tables you have started, and lines whose `<...>` codes differ from the game's.

## 4. Build the mod

    python translate.py build --game <your game files> --work my-translation --replace es --game-version 2.0.1
        --id pokopia_in_my_language --name "Pokopia in my language" --authors "You" --out <your game's mods folder>

- `--replace` is the game language your translation takes the place of: the language your players have the game in (see "State"
  above). They see your text where that language's was.
- **Only complete tables go in.** A table with a line still to do stays as the game has it, in the replaced language. This keeps
  the game's own text out of your mod: a half-done table would have to carry the game's lines for the rest.
- The result is a folder with `mod.toml` and two small patches. Start the game with it in `mods` to try it.
- To share it, pack it: `python mdk/tools/pack.py <the mod folder>` makes a `.pkmod`.

## 5. Work with others

    python translate.py export my-translation shared

`shared` holds your translations alone (line numbers and your words). That folder can go online, into a repository, to a friend.
Whoever has it and their own dump gets a work folder with everything filled in:

    python translate.py extract --game <their game files> --from en --out work --fill shared

Do the same after a game update: extract from the new files with `--fill`, and translate what is new.

## Limits

- A translation fits one version of the game's files. `build` refuses other files than the work folder was made from.
- One translation can take the place of one language; two mods replacing the same language do not mix.
- Letters the game's font for the replaced language does not have may not show. This has not been checked. Choosing a replaced
  language whose alphabet is close to yours is the safe way.
- Text that is part of a picture is not text: it stays.
- A few of the game's tables are stored in another way (14 of 2,671 in 2.0.1) and are left out.

## How it works

The game keeps its text in a data bank: `LD_C0_R.BIN` holds entries, `LI_C0_R.IDX` says where each one is. A table of lines is one
entry a language, nine entries in a row. `build` makes a new entry for each complete table, adds it at the end of the bank, and points
the replaced language's line of the index at it. The two patches say exactly that: "the player's whole bank, then these new entries"
and "the player's index, with these lines changed". `tests/translation_kit_test.py` runs all of it on a made-up bank.
