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
- There is a list of logging contexts in the config file on the application side. You do not have to call any ```InitLogging()``` function in your code. Just use the logging API.
- The configuration file has a fixed name ```logging.json``` and resides in the directory of the adaptive application's configuration data (**/opt/&lt;AppName&gt;/etc**).
-  Developers have control over respective log output, and use DLT Viewer or similar tools to read the logs.
### Example
Configuration file for an application (optional) is structured as follows:
```json
{
	"appId": "App1",
	"appDesc": "App1 general description",
	"logfilePath": "/tmp",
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
	},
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
    - yes =  this value is used (kWarn in example), no = global default is used -- normally set by your code's **InitLogging()** call

**Note** Whichever options are **not set** the values used come from the call to ```InitLogging()``` function. If this function does not get called before actual logging, then some defaults are used, and AppId is set to PID of the process (this happens only if both no config file is provided **and** ```InitLogging()``` has not been called before)

### When do logs appear on console
This depends on the following options: ```logMode```, ```logLevelThresholdConsole```, ```logLevel```.
If ```logMode``` includes ```kConsole``` then log messages that are more severe than ```logLevelThresholdConsole``` will appear on the console. If the context is silenced or its ```logLevel``` is set to higher severity than ```logLevelThresholdConsole``` then only messages above ```logLevel``` will be appearing on the console.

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
The specific requirements as to "what has to be put where" are not yet present, but infratructure is provided.
An example file can be found in `./etc/log-channels.json`
The file has multiple sections.

- **channels** specifies log channels: with their IDs (4-byte), UDP source port, reported ECU ID
- **channelAssignments**: based on AppID and CtxID the packets can be assigned to certain log channel
- **messageThresholds**: specifies filter thresholds based on AppId and CtxId
- **defaultChannel**: if no channelAssignment has been matched, this channel is used
- **defaultThresold**: if no messageThreshold matched, this threshold is used to filter the messages

### Overriding the config file path at runtime

By default the datarouter reads `log-channels.json` from `./etc/log-channels.json` relative to its working directory. The path can be overridden at startup using the `-c` / `--config` flag:

```bash
./datarouter --no_adaptive_runtime --config /path/to/log-channels.json
```

This is useful for image-level configuration (different deployment images can supply different channel layouts without recompilation) or for manual testing against a local config file without modifying the installed `etc/` tree.

Similarly, the non-verbose configuration file (`class-id.json`) can be overridden with `-C` / `--nv-config` or with the `MW_LOG_NV_CONFIG_FILE` environment variable:

```bash
./datarouter --no_adaptive_runtime --nv-config /path/to/class-id.json
MW_LOG_NV_CONFIG_FILE=/path/to/class-id.json ./datarouter --no_adaptive_runtime
```

`-C` / `--nv-config` takes precedence. The environment variable is ignored if it is empty or names a missing file.

When no override is provided the datarouter uses its default paths: `./etc/log-channels.json` for the channel configuration and `/opt/datarouter/etc/class-id.json` for the non-verbose configuration.
