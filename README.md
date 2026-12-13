# Trazo

![Trazo after tracing "casa": the word has become a road and a red car drives along it](docs/screenshot.png)

Trazo teaches children to write letters. Pick a letter or a word, and Trazo
draws it on notebook lines with each stroke numbered and arrows showing the
way. The child puts a finger (or the mouse) on the green dot and follows the
line. When every stroke is done, the letters turn into a road and a little car
drives the route they traced.

It knows capitals, lowercase print, digits, ñ, and accented vowels
(á é í ó ú ü), so Spanish words like `camión` or `ñandú` work.

Lifting the finger or wandering off the line keeps what's been traced; the
green dot shows where to pick up again.

**Drawings** mode traces shapes (circle, square, triangle, rectangle, diamond,
star, heart) and simple pictures (house, car, truck, caravan, tree, sun, boat,
fish). When the last stroke is done, the picture colours itself in.

## Shortcuts

| Key            | Action                   |
| -------------- | ------------------------ |
| A–Z, 0–9       | Pick that letter         |
| Ctrl+D         | Letters or drawings      |
| Ctrl+L         | Type a letter or word    |
| Space / →      | Next one                 |
| ←              | Previous one             |
| Ctrl+R         | Start over               |
| Ctrl+Z         | Undo the last stroke     |
| Ctrl+Shift+Z   | Redo                     |
| Esc            | Back to tracing          |
| F11            | Fullscreen on or off     |
| ?              | Show or hide shortcuts   |
| Ctrl+Q         | Quit                     |

Trazo opens fullscreen. Quitting is Ctrl+Q rather than Q, so a child pressing keys can't close it.

`trazo casa` opens straight on a word.

## Build

```sh
bin/build     # build/trazo
bin/test      # tests, offscreen
bin/install   # makepkg -fsi, adds Trazo to the app launcher
```
