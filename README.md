# Digital Music Manager (DMM)

A text-based C program that manages a digital music collection using a dynamic **doubly linked list**.

## Features

| # | Command | What it does |
|---|---------|--------------|
| 1 | load | Reads every record from `musicPlaylist.txt` into the list (each record is inserted at the end) |
| 2 | store | Writes the whole list back to `musicPlaylist.txt` |
| 3 | display | Prints all records, or only those by one artist |
| 4 | insert | Adds a new record at the front of the list |
| 5 | delete | Removes a record by song title |
| 6 | edit | Edits any attribute of a record found by artist |
| 7 | sort | Sorts by artist, album, rating, or times played |
| 8 | rate | Changes a song's rating (1-5) |
| 9 | play | Plays songs in order, starting from a chosen song |
| 10 | shuffle | Plays every song once in random order |
| 11 | exit | Saves and quits |

## Record attributes

- Artist (string)
- Album title (string)
- Song title (string)
- Genre (string)
- Song length (`struct Duration` with minutes and seconds)
- Times played (integer)
- Rating (1-5)

## Data file format

`musicPlaylist.txt` has one record per line:

```
Artist,Album,Song,Genre,minutes:seconds,timesPlayed,rating
"Swift, Taylor",1989,Shake It Off,Pop,3:39,5,4
```

Wrap a field in double quotes if it contains a comma.

## Build and run

```bash
git clone https://github.com/YOUR_USERNAME/DigitalMusicManager.git
cd DigitalMusicManager
gcc -Wall -std=c99 -o dmm main.c dmm.c
./dmm
```

Or, if `make` is installed: `make` then `./dmm`.

On Windows, run `dmm.exe` instead of `./dmm`.

## Project files

| File | Purpose |
|------|---------|
| `main.c` | Menu loop |
| `dmm.h` | Structs and function declarations |
| `dmm.c` | Linked list and all menu commands |
| `musicPlaylist.txt` | Sample data |
| `Makefile` | Build instructions |

## Run with Docker

```bash
docker compose run --rm dmm
```

Your changes are saved to `musicPlaylist.txt` on your computer.
