
<img width="3000" height="1000" alt="Noxium Banner Image" src="https://github.com/user-attachments/assets/8397ccd0-b4c5-43b0-b83d-edee1cada9ee" />

<div align="center">
  <h1>Noxium</h1>
  <p>
    <strong>Roblox MacOS External</strong><br>
    ARM64 & X86_64 - version-b1d67a8b6a484cff<br>
    https://discord.gg/urJGFzdA3s
  </p>
</div>

> [!CAUTION]
> This project is intended strictly for educational and research purposes only.
> It is not designed, intended, or endorsed for use in any form of cheating, hacking, or violation of a game's Terms of Service.
>
> The author assumes no responsibility for how this code is used by others. Any misuse is solely the responsibility of the end user.
>
> By using or modifying this code, you agree that you understand and accept these terms.

> [!NOTE]
> This is a **WORK IN PROGRESS PROJECT!!!** Expect things to be unfinished or buggy. You can feel free to contribute however you like.


<div align="center">
    <br><br><a href="https://github.com/yeenrux/Noxium-Site">Noxium's Website Repo</a>
</div>

<br>

## Installation

Run the following command in your terminal:

```bash
curl -fsSL https://noxium.yeenrux.dev/other/install.sh | bash
```

Or you can, [download the source code](https://github.com/yeenrux/Noxium-Revival/archive/refs/heads/main.zip) and install manually via building.


## Dumping offsets

1. Download the 2.2.4 place file from [Theo's Rbx Dumper V2](https://git.imtheo.lol/theo/RbxDumperV2/releases/download/2.2.4/release.zip).
2. Extract the zip and open `place.rbxl` in [Roblox Studio](https://create.roblox.com/docs/studio/setup).
3. Publish the place to Roblox.
4. Open Terminal in this repo's root folder and run `./codesign.sh`.
5. Join the published dumper game in Roblox.
6. Run `./dumper/build.sh`.
7. Run `./dumper/build/dumper` to dump offsets for the running client.

Offsets go to `backend/src/update`. If that folder isn't there, they go to `dumper/build`.

## Todo

- [ ] example
- [x] example

<br>

This project uses my [POC Mac External](https://github.com/yeenrux/Roblox-POC-Mac-External) as a modified base.<br>
This project's dumper is inspired by [Theo's Rbx Dumper V2](https://git.imtheo.lol/theo/RbxDumperV2/releases/tag/2.2.4). Much love to Theo <33<br>

<div align="center">
  <strong>REPORT CRASHES TO @yeenrux ON DISCORD OR OPEN AN ISSUE IN THIS REPO!</strong><br>
  https://discord.gg/urJGFzdA3s
</div>
