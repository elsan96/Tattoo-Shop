# Tattoo Shop

A tattoo shop simulator for Windows, in the style of Supermarket Simulator: start with one chair and a few hundred dollars, tattoo, pierce and remove tattoos by hand right on the customer's body (more than 1500 designs that unlock level by level), sell punk accessories and aftercare, hire people, decorate the shop and buy supplies in the open neighbourhood. One to four players. Persian and English.

![The shop](Pictures/10_full_hall.png)

![The menu](Pictures/menu.png)

## What is where

| Folder | Contents |
| --- | --- |
| `TattooShop/` | The Unreal Engine 5.9 project: C++ in `Source/`, assets in `Content/`, scripts in `Tools/` |
| `Art/Blender/` | Python scripts and `.blend` files that make the models |
| `Art/Assets/` | Downloaded models the scripts start from, and `CREDITS.txt` |
| `Art/Textures/` | Textures the scripts and Unreal start from |
| `Art/Export/` | Layouts and lists the scripts hand to Unreal. The models themselves are made again by the scripts and are not in the repository; the imported ones are in `TattooShop/Content/` |
| `راهنمای بازی.txt` | Player's guide in Persian |

## Build

Needs Unreal Engine 5.9, Visual Studio 2022 with C++ and a Windows SDK. The scripts contain the engine and Blender paths of the computer they were written on; change those first.

1. Open `TattooShop/TattooShop.uproject`, let it compile, and press Play.
2. `TattooShop/Tools/package.sh` (Git Bash) makes the finished game in `Game/Windows` and tests it.

The finished `.exe` is not in the repository, because it is over GitHub's 100 MB file limit.

The songs are not in the repository either. The game runs without them; to add your own, put them in `Music/Menu`, `Music/Shop` and `Music/Street`, run `Art/Blender/build_music.py` in Blender and then `TattooShop/Tools/setup.bat`.

## Playing online

Friends on the same network, or with an open port 7777 (UDP), join by address. To join with a short room code instead, the game uses Epic Online Services. That needs your own keys, which are not in the repository: make a product and a Peer2Peer client in the Epic developer portal, and put `ProductId=`, `SandboxId=`, `DeploymentId=`, `ClientId=` and `ClientSecret=` in `Online/epic.txt`, one per line. `package.sh` puts them in the finished game. `TattooShop/Tools/onlinetest.sh` tests it with two copies of the game. Room codes have been tested through Epic with two copies of the game on one computer, not yet between two computers.

## Credits

Cars, clothes, hair, textures and fonts by other people are listed with their licences in [Art/Assets/CREDITS.txt](Art/Assets/CREDITS.txt). Most need their authors named wherever the game is shared. Car names and badges belong to their makers.
