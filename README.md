<div align="center">

# Axuaura Bot

**A new take on XP and economy for your Discord Server**

![C++26](https://img.shields.io/badge/C%2B%2B-26-00599C?logo=cplusplus&logoColor=white)
![D++](https://img.shields.io/badge/D%2B%2B-10.1.7-5865F2?logo=discord&logoColor=white)
![SQLite](https://img.shields.io/badge/SQLite-003B57?logo=sqlite&logoColor=white)
![Docker](https://img.shields.io/badge/Docker-ready-2496ED?logo=docker&logoColor=white)
[![License: AGPL v3](https://img.shields.io/badge/License-AGPL_v3-blue)](LICENSE)

[Features](#features) · [Screenshots](#screenshots) · [Quick Start](#quick-start) · [Server Setup](#server-setup) · [How It Works](#how-it-works) · [Commands](#commands) · [Configuration](#configuration) · [Hosting](#hosting)

</div>

---

<h2 align="center">Features</h2>

| Feature | Description |
| --- | --- |
| **Economy** | Earn aura by chatting, lose it for a variety of reasons, and spend it on role colours and banners. |
| **Games** | Slots and small gambling games, and server wide polls. |
| **Bazaar** | A rotating shop for roles, banners, and XP boosters. Let your users pick their own role colours with style. |
| **Levels** | Full XP system where you can earn XP through chatting and VC and watch your level banner get fancier with each level. |
| **Reliability** | Automated backups, restarts for prolonged network drops, and incredibly light on resources. |

<h2 align="center">Screenshots</h2>

<table>
  <tr>
    <td><img src="https://cdn.scallion.uk/raw/zcMqUu.png" alt="aura loss" width="100%"></td>
    <td><img src="https://cdn.scallion.uk/u/lcSkRp.png" alt="bazaar" width="100%"></td>
  </tr>
  <tr>
    <td><img src="https://cdn.scallion.uk/u/zAiETZ.png" alt="level banners" width="100%"></td>
    <td><img src="https://cdn.scallion.uk/u/IRGsB6.png" alt="starboard" width="100%"></td>
  </tr>
  <tr>
    <td><img src="https://i.imgur.com/RHUGVWQ.gif" alt="gambling" width="100%"></td>
    <td><img src="https://cdn.scallion.uk/u/a09Yfm.png" alt="diagnostics" width="100%"></td>
  </tr>
</table>

<h2 align="center">Quick Start</h2>

Axuaura is made entirely in C++26 with the goal of being extremely lightweight. You can either build from source (instructions not provided) or use Docker Compose on an x86-64 machine. 

The bot idles at around 32 MiB of RAM (up to ~256 MiB under load), and needs ~300 MiB of disk space for the Docker image. 

1. Create a bot at the **[Discord Developer Portal](https://discord.com/developers/applications)** and copy the token.
2. Enable the **Server Members** and **Message Content** intents.
3. Invite it to your server with the `bot` and `applications.commands` scopes, with permissions to view channels, send messages, embed links, attach files, read message history, use external emojis and manage roles.
4. Add the following `docker-compose.yml` and add your token:

```yaml
services:
  bot:
    image: ghcr.io/joshuazcchen/axuaura:latest
    environment:
      BOT_TOKEN: ""
      DATABASE_PATH: /data/database.sqlite
      BOT_STATUS: "ponderin"
      TZ: "UTC"
      BACKUP_DAYS: "3"
    volumes:
      - axuaura-data:/data
    restart: unless-stopped

volumes:
  axuaura-data:
```

5. Run `docker compose up -d`.

<h2 align="center">Server Setup</h2>

**1. Enable aura (required).** Aura gain will only occur in specifically permitted channels. By default, no channels are permitted. List all allowed channels in one run as the settings command overwrites previous configurations.

```
/settings config setting:allowed_channels value:#general #off-topic #memes
```

**2. Set a level up channel** (optional, if unset, level up messages will be sent in the active channel).

```
/settings config setting:levelup_channel value:#levels
```

**3. Add reward roles** (optional).

```
/settings levelrole level:5 role:@Level 5
/settings xpboostrole mult:1 role:@Patron
/settings aurarole position:no1 role:@Most Aura
```

`mult:1` means +1, so anyone with the role earns 2x XP. For aura rank roles, only the top and bottom 3 can be set and will be synced every 10 minutes to the respective users (`no1`–`no3` (top 3), `bot1`–`bot3` (bottom 3)). They also get added to the shop, you can disable those roles being purchaseable with `/bazaar admin obt`.

**4. Set up Starboard** (optional).

```
/starboard add channel:#general
/settings config setting:sb_channel value:#starboard
```

**5. Stock the Bazaar** (optional). Use a channel only the bot can post in.

```
/bazaar admin setchannel channel:#bazaar
/bazaar admin add type:Role cost:5000 role:@Purple
/bazaar admin refresh
```

Banners must be in `assets/bg/bazaar/`. Users with negative aura can purchase items costing negative aura. The bot treats your balance and cost as the absolute value of your aura, as well as applying a check for signs.

<h2 align="center">How It Works</h2>

### Aura

Aura is tracked per server and can go negative. All of this applies only in allowed channels.

| Event | Default effect |
| --- | --- |
| Any message | 10% chance of +5 |
| A (common) link which fails to embed, or is posted without permissions | −100 |
| An image attachment which fails to load | −100 |
| Listed in `specials` (passive aura loss) | 1% chance per message of −100 |
| Item drop (any item from the bazaar weighted by cost) | 1 in 1,000 chance per message |

Failed links and images share a 30-second cooldown. Item drops match the sign of your aura (users in negative aura can only obtain negative aura items). Duplicate roles and banners are automatically sold back to the Bazaar for 10% face value.

### XP and levels

Messages give 15–30 XP once a minute in any channel. Voice gives the same per full 10 minutes, all voice XP is awarded when you next leave VC or deafen. Each level costs 10% more than the last up to 7,500 XP. 

| Level | 5 | 10 | 20 | 40 | 60 |
| --- | --- | --- | --- | --- | --- |
| **Total XP** | 346 | 1,013 | 3,825 | 30,086 | 154,261 |
| **Messages** | ~16 | ~45 | ~170 | ~1,337 | ~7000 |

The (default) level card art changes at levels 10, 20, 40, and 60.

### Games

- **Coin flip** (`/gamble flip`): 50% chance to win, returns 1.5x your bet on a loss.
- **Slots** (`/gamble slots`): pairs return 1.5x to 5x, triples 3x to 500x.
- **Duels** (`/duel`): odds are determined based on the two users' combined aura (limited to 10–90%). A challenger needs 1.33x the bet and incurs additional penalty if they lose despite being the aggressor.
- **Smite** (`/smite`): sacrifice at least 10,000 aura to push someone else's aura toward zero by a third of that.
- **Bets** (`/bet`): an admin opens a bet, users can stake aura, and winners split the pot based on how much they staked.

If your aura is negative, use negative numbers for `/gamble` and `/smite`. Duel bets are always positive.

<h2 align="center">Commands</h2>

| Area | Commands |
| --- | --- |
| **Aura** | `/aura` `/auraboard` `/smite` |
| **Games** | `/gamble` `/coinflip` `/duel` `/bet` |
| **Shop** | `/inventory` `/bazaar sell`, plus buttons on the Bazaar post |
| **Levels** | `/level` `/leaderboard` `/fixlevel` |
| **Info** | `/diagnostics` `/credits` |
| **Right-click a message** | `starboard` |
| **Admin** | `/settings` `/starboard` `/bazaar admin` `/movaura` `/setlevel` `/echo`, `/bet start` and `end`, Right click a message: `mkshm` (trigger the aura loss message), and `giveitm` (trigger an item drop) |

<h2 align="center">Configuration</h2>

The compose file above covers the environment variables. Only `BOT_TOKEN` is required.

Change per-server settings with `/settings config`. An empty `value` will return the existing value.

| Setting | Default | Meaning |
| --- | --- | --- |
| `allowed_channels` | none | Channels with aura loss/gain active |
| `levelup_channel` | same channel | Level announcements |
| `non_eng_ch` | none | Channel with multilingual aura loss replies (the bot only natively supports English, but a handful of non english messges are provided.) |
| `specials` | none | Users with passive aura loss |
| `aurachancegain` / `aurapassiveamt` | 10 / 5 | Percent chance and amount of passive aura |
| `auralossamt` / `auralosscd` | 100 / 30 | Aura loss amount and cooldown seconds |
| `XP_MIN` / `XP_MAX` / `XP_COOLDOWN` | 15 / 30 / 60 | XP per message and cooldown seconds |
| `sb_channel` | none | Starboard destination |
| `sb_pos_cost` / `sb_neg_cost` | 1000 | Starboard price (positive and negative) |

<h2 align="center">Hosting</h2>

- **Update:** `docker compose pull && docker compose up -d`
- **Backups:** daily snapshots are saved next to the database. Move them out of the docker image using `docker compose cp bot:/data ./axuaura-backup`.
- **Watchdog:** the bot exits after recovering from a network outage so Docker restarts it. This needs `ping` in the image. It will ping 1.1.1.1 every minute to ensure network connectivity.
- **Custom emojis:** emoji IDs are built into the source. You will need to modify the source for now until a later version corrects this.

Configuration of the database directly can be done directly through `sqlite3` or using the provided `axuctl` tool.

`axuctl` edits the database directly, run it with the same `DATABASE_PATH` as the bot.

```
axuctl badge grant|revoke <user_id> <badge_id>
axuctl badge list <user_id>
axuctl xpboost set <user_id> <mult> [hours] # 0 hours = permanent
axuctl xpboost clear|info <user_id>
axuctl bg global set <user_id> <filename> <artist> <invert 0|1>
axuctl bg global clear|info <user_id>
axuctl guild set <guild_id> <key> <value>
axuctl guild get <guild_id> <key>
axuctl guild list <guild_id>
```

Global banners go in `assets/bg/custom/` and badges in `assets/badges/<badge_id>.png`. Restart the bot after `guild set`.

## License

[AGPL-3.0-or-later](LICENSE)
