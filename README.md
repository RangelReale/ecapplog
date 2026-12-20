# ECAppLog

ECAppLog is a networked logging GUI, intended to be used by programmers debugging code in a local computer.

![Mac screenshot](./doc/ecapplog_mac.png)

It listens at TCP localhost:13991, waiting for applications to connect and send log messages. The protocol is very straightforward, sized binary messages with JSON-based payloads. See [Protocol](#protocol) for more details.

This is a Qt-based C++ desktop application, so it is cross-platform (Windows, Mac and Linux), and tries to use as few resources as possible.

## Requirements

Windows 10 (version 1809) or later, 64-bit.

macOS 13 (Ventura) or later. The released package is signed and notarized, and runs on Apple Silicon
and Intel Macs.

## Interface

The interface is based on `applications` containing `categories`. One tab will be created for each connected application, and inside these, one tab will created for each category.

Two category tabs are created by the application itself, and always come first: `ALL`, when `View -> Group categories` is enabled, which shows every category of the application in a single list, and `ERROR`, which collects its error and warning logs. Both show the category each line came from in the `Category` column. Grouping is an addition, so the category tabs go on receiving their own logs while it is enabled.

Each log list has a header with a column per field: `Time`, `Priority`, `Application`,
`Category`, `Message` and `Source`. The columns can be resized and reordered by dragging the
header, and the layout is shared by every log list and remembered between runs. `Application`
and `Category` only appear once a log arrives that has one, so an ordinary category tab shows
four columns.

Multiple windows can be created, and docked inside the main window or float outside it.

Tabs (application and/or category) can be added to a filter, and shown together in a special `FILTER` application, grouped in single or multiple tabs.

Right-clicking the tabs and logs shows context menus with more options.

## Features

 * JSON parsing in worker thread
 * Category items-per-second throttling, decrease amount of screen refreshs if high rate of logs
 * Pause and resume
 * Multiple windows and fiters
 * Slight variation of text color in each line to ease reading
 * Try parse JSON from text selection in detail window (even if escaped)
 * Multi-line string values in the detail window's JSON are shown across lines, not as `\n` escapes
 * Resizable, reorderable log columns, remembered between runs
 * Optional check for a newer version, once a day. It is off until `Check for updates automatically` is turned on, in the `Help` menu or on the Mac in the `ECAppLog` menu

## Protocol

ECAppLog uses TCP because ordering is very important, and messages cannot be lost.

The GUI listens at localhost, TCP port 13991.

The protocol has no authentication, so localhost is the default. To accept connections from
applications running in a container or a virtual machine, opt in to binding all interfaces:

```
# Mac
defaults write com.rangelreale.ECAppLog listen_all_interfaces -bool true
# Linux: set listen_all_interfaces=true in ~/.config/rangelreale.com/ECAppLog.conf
# Windows: set listen_all_interfaces to true under HKCU\Software\RangelReale\ECAppLog
```

Each protocol message must have this binary format:

```
<uint8_t command><uint32_t payload_size_bytes><bytes... payload>
```

All strings should be UTF-8 encoded, and all binary data should use network byte order.
A single message payload may be at most 16 MB; larger frames are rejected and the connection is
closed.

Currently 2 commands are defined:

**CMD_BANNER (99)**

```
<99><payload size><ECAPPLOG Name-of-application>
```

This must be the first command sent after the connection is established. It sets the application name to be shown at the application tab bar.

**CMD_LOG (0)**

```
<0><payload size><{"time":"2022-04-17T11:32:13.123","priority":"INFORMATION","category":"server","message":"Server started"}>
```

 * Time must ALWAYS be UTC with milliseconds, using this format: `yyyy-MM-ddThh:mm:ss.zzz`
 * Priority must be one of: `TRACE`, `DEBUG`, `INFORMATION`, `NOTICE`, `WARNING`, `FATAL`, `CRITICAL`, `ERROR`
 * If category is blank, it will be added to the `<unknown>` category

 Optional fields:

 * `source` [string]: sets the original source this log came from, for example, the JSON in the original format, or the raw Apache log line. It is shown in the `Source` column as a single line, whitespace collapsed, cut only where the column is too narrow for it - widen the column, hover the cell for the whole value, or right-click a log and select `Details` to read it with its own line breaks. This field isn't parsed, besides indenting JSON if it is detected as such.
 * `original_category` [string]: if set, the log's `Category` column shows this. Use this to indicate this log was redirected from another category.
 * `extra_categories` [string array]: duplicate the log in more categories besides the main one.
 * `color` [string]: if set, use this foreground color instead of the priority default one. Format must be `#RRGGBB` (the `#` character is required).
 * `bgcolor` [string]: if set, use this background color. Format must be `#RRGGBB` (the `#` character is required).

## Clients

 * C++ - [ecapplog-cpp](https://github.com/RangelReale/ecapplog-cpp)
 * Go - [ecapplog-go](https://github.com/RangelReale/ecapplog-go)

## Applications

 * [panyl-ecapplog](https://github.com/RangelReale/panyl-ecapplog) - Panyl is a Golang library to parse logs that may have mixed formats, like log files for multiple services in the same file.

## Screenshots

Windows  
![Windows screenshot](./doc/ecapplog_win.png)

Mac  
![Mac screenshot](./doc/ecapplog_mac.png)

Linux  
![Linux screenshot](./doc/ecapplog_linux.png)

## Author

Rangel Reale (rangelreale@gmail.com)
