# Third-party code of the Archipelago layer

Header-only libraries the in-game Archipelago client builds on, copied
unchanged except for trimming to the headers and licence files. The versions
are those the client library's own test pins (apclientpp `test/CMakeLists.txt`).

| Folder | Project | Version | Licence |
| --- | --- | --- | --- |
| `apclientpp/` | [black-sliver/apclientpp](https://github.com/black-sliver/apclientpp) | `6b28cc1781006deae0e28c61752d11a83819585a` | MIT |
| `wswrap/` | [black-sliver/wswrap](https://github.com/black-sliver/wswrap) | `aeba7ac428028723fb26ce92488f260660f786b1` | MIT |
| `websocketpp/` | [zaphoyd/websocketpp](https://github.com/zaphoyd/websocketpp) | `4dfe1be74e684acca19ac1cf96cce0df9eac2a2d` | BSD-3-Clause and others (`COPYING`) |
| `asio/` | [chriskohlhoff/asio](https://github.com/chriskohlhoff/asio) | `f693a3eb7fe72a5f19b975289afc4f437d373d9c` | Boost Software License 1.0 |
| `json/` | [nlohmann/json](https://github.com/nlohmann/json) | v3.12.0 (`55f93686c01528224f448c19128836e7df245f72`) | MIT |

Secure connections (`wss://`, which archipelago.gg uses) link OpenSSL from
the system: MSYS2 UCRT64 `mingw-w64-ucrt-x86_64-openssl`, the distribution's
`libssl-dev` on Linux.
