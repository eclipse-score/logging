<!-- ----------------------------------------------------------------------------
  Copyright (c) 2026 Contributors to the Eclipse Foundation

  See the NOTICE file(s) distributed with this work for additional
  information regarding copyright ownership.

  This program and the accompanying materials are made available under the
  terms of the Apache License Version 2.0 which is available at
  https://www.apache.org/licenses/LICENSE-2.0

  SPDX-License-Identifier: Apache-2.0
----------------------------------------------------------------------------- -->

# Logging configuration

The JSON-based configuration system provides predictable and manageable logging behavior.

## logging.json file

[logging.json configuration](https://github.com/eclipse-score/baselibs/tree/main/score/mw/log#configuration)

### Logging Context

The logging API creates logger instances with specific context names. For example, mw::log implements this as:

```c++
CreateLogger("Ctx1").LogInfo() << "Hello, world!";
```
When logging to different contexts you are able to filter the logs coming from a particular context. It makes sense to use subsystem or component name abbreviation as context ID.
### How configuration works
- There is a list of logging contexts in the config file on the application side. No initialization function is needed in your code: use the logging API directly.
- The configuration file has a fixed name ```logging.json``` and resides in the directory of the adaptive application's configuration data (**/opt/&lt;AppName&gt;/etc**).
-  Developers have control over respective log output, and use DLT Viewer or similar tools to read the logs.
### Example
Configuration file for an application (optional) is structured as follows:
```json
{
	"appId": "App1",
	"appDesc": "App1 general description",
	"logFilePath": "/tmp",
	"logLevel": "kWarn",
	"logLevelThresholdConsole": "kError",
	"logMode": "kRemote",
	"contextConfigs": [
	{
		"name": "ctx1",
		"logLevel": "kError"
	},
	{
		"name": "ctx2",
		"logLevel": "kWarn"
	}
	]
}
```
### How the translation of this file works
- application ID is set to **App1**
- logMode **kRemote** is enforced across the application
- context log level for, e.g., **ctx1**, is inferred from the following places:
  - defined in **contextConfigs** in the application defaults?
    - yes =  this value is used (kError in example), no = continue;
  - default **logLevel** for the application is defined
    - yes =  this value is used (kWarn in example), no = the built-in default is used (kWarn)

**Note** Built-in defaults are used for all options that are **not set** in any configuration file. The default AppId is **NONE**.

### When do logs appear on console
This depends on the following options: ```logMode```, ```logLevelThresholdConsole```, ```contextConfigs```.
If ```logMode``` includes ```kConsole``` then log messages with the severity ```logLevelThresholdConsole``` or higher appear on the console. If the context has its own ```logLevel``` in ```contextConfigs```, this level is used instead of ```logLevelThresholdConsole```.

### What the options are
Here is a short list of possible values and how to combine these:
- ```logLevel``` values, severity decreasing, are exclusive, you can use only one:

logLevel | Severity
---------|---------
kOff | No logging
kFatal | Fatal error, not recoverable
kError | Error with impact to correct functionality
kWarn | Warning if correct behavior cannot be ensured
kInfo | Informational, providing high level understanding
kDebug | Detailed information for programmers
kVerbose | Extra-verbose debug messages (highest detail of information)
- ```logMode```'s are combined with or (```|```) operator, e.g., ```kRemote|kConsole```, the effect is that both are used

logMode | logSplained
---------|---------
kRemote | Sent remotely to DLT daemon, and further via DLT protocol out
kFile | Save to file in a directory
kConsole | Forward to console

## log-channels.json

DLT protocol provides a possibility to define different log channels.
These channels are different in our implementation in that they use different source port, so effectively datarouter splits the DLT datastream between a number of receiving channels, based on the configuration.

This file contains the configuration of log channels. Some ECUs are required to have more than one channel for DLT logs, some have only one. This is required by the central test department, so that the amount of logs stored can be reduced.
The specific requirements as to "what has to be put where" are not yet present, but infrastructure is provided.
An example file can be found in `./etc/log-channels.json`
The file has multiple sections.

- **channels** specifies log channels: with their IDs (4-byte), UDP source port, reported ECU ID
- **channelAssignments**: based on AppID and CtxID the packets can be assigned to certain log channel
- **messageThresholds**: specifies filter thresholds based on AppId and CtxId
- **defaultChannel**: if no channelAssignment has been matched, this channel is used
- **defaultThreshold**: if no messageThreshold matched, this threshold is used to filter the messages (the old spelling **defaultThresold** is still accepted)

### Overriding the config file path at runtime

By default the datarouter reads `log-channels.json` from `./etc/log-channels.json` relative to its working directory. The path can be overridden at startup using the `-c` / `--config` flag:

```bash
./datarouter --no_adaptive_runtime --config /path/to/log-channels.json
```

This is useful for image-level configuration (different deployment images can supply different channel layouts without recompilation) or for manual testing against a local config file without modifying the installed `etc/` tree.

Similarly, the non-verbose configuration file (`class-id.json`) uses a compiled-in deployment path when no override is given, and can be overridden with `-C` / `--nv-config`:

```bash
./datarouter --no_adaptive_runtime --nv-config /path/to/class-id.json
```

When neither flag is provided the datarouter uses its compiled-in default paths: `./etc/log-channels.json` for the channel configuration and a fixed deployment path for the non-verbose configuration.
