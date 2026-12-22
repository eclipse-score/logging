..
   # *******************************************************************************
   # Copyright (c) 2026 Contributors to the Eclipse Foundation
   #
   # See the NOTICE file(s) distributed with this work for additional
   # information regarding copyright ownership.
   #
   # This program and the accompanying materials are made available under the
   # terms of the Apache License Version 2.0 which is available at
   # https://www.apache.org/licenses/LICENSE-2.0
   #
   # SPDX-License-Identifier: Apache-2.0
   # *******************************************************************************


Logging Architecture
====================

.. document:: Logging Architecture
   :id: doc__logging_module_architecture
   :status: draft
   :version: 1
   :safety: ASIL_B
   :security: NO
   :realizes: wp__feature_arch

Overview
--------
The logging feature provides a standardized logging framework for C++ and Rust projects using Bazel build system.

Description
-----------

The logging feature has two parts: the ``mw::log`` library that applications
link against and ship as part of their own binary, and the ``datarouter``
daemon that runs as its own process. Applications never talk to ``datarouter``
directly; ``mw::log``'s remote backend writes log records into a shared-memory
segment and hands control over to ``datarouter`` through a shared-memory and
`mw::com message-passing <https://eclipse-score.github.io/communication/latest/message_passing.html>`_
session; guaranteeing Freedom from interference (FFI) for the application and its
logging subsystem. Rust applications reach that same remote backend too, via
the ``score_log_bridge`` described below, so ``datarouter`` sees one uniform
set of sessions regardless of which frontend produced them.

mw::log
*******

The ``mw::log`` library spans across two repositories:

``score_baselibs/score/mw/log`` provides the Cpp frontend API, console backend, static recorder composition and
the ``score_log`` Rust facade that gives Rust code the same API surface, modelled on Rust's own ``log`` crate.
This allows `baselibs <https://eclipse-score.github.io/baselibs/main/>`_ and `mw::com <https://eclipse-score.github.io/communication>`_
to log to the same backends as applications, and providing a common logging API for all
components. The library is linked into applications and shipped as part of their binary.

``score_logging/score/mw/log`` provides concrete file, remote/DLT, syslog, and slog
recorders, plus the ``score_log_bridge`` that implements score_log
`Log` trait and forwards records over FFI into those same
recorders, so a Rust application ends up writing through the identical
remote backend.

Both repositories own their own safety plan, phase gates, and governance. The
cross-repository contract is the Recorder interface and static ``backend_table``
registration. The existing C ABI seam is not used for static composition.
Runtime plugin loading remains experimental and is not a supported
production capability.

.. uml:: _assets/mw_log_repository_boundary.puml

Datarouter
**********

The Datarouter is the Diagnostic log and trace (DLT) daemon.
See :doc:`the Datarouter component <../../../components/datarouter/index>`
for its requirements and detailed design.

The diagram highlights the logging components and traces the
remote DLT path a log message takes once it leaves an application, including
a Rust application whose ``score_log_bridge`` registers as a recorder the same
way the C++ remote backend does and writes into its own shared-memory segment
for ``datarouter`` to read.

.. uml:: _assets/remote_logging.puml

Design Constraint
-----------------

The logging function is not safety relevant (its output can not be used for safety functionality).
But it must be usable also for safety related applications, hence the design shall guarantee Freedom From Interference (FFI).

Requirements
------------

The requirements for the feature architecture are defined in the `requirements` section of the feature documentation in the project repository.

Architecture Decomposition
*******************************************

The feature is decomposed into a QM component which delivers the functionality and ASIL components
providing the interface (divided into frontend and backend) which are included into the context of the using application.
The frontend interface which is included by the users is deployed in the baselibs module.
This is to avoid cyclic dependencies, as the other baselibs components want to use logging functions
but also the logging components want to use baselibs functions.

Static Architecture
-------------------

.. feat_arc_sta:: Feature Architecture Logging
   :id: feat_arc_sta__logging__static_view
   :security: YES
   :safety: ASIL_B
   :status: valid
   :version: 1
   :includes: logic_arc_int__log_cpp__logging, logic_arc_int__log_rust__logging_rust, logic_arc_int__logging__shared_memory, logic_arc_int__logging__datarouter_msg_client
   :fulfils: feat_req__logging__log_sources_user_app, feat_req__logging__asil_support, feat_req__logging__compat_dlt, feat_req__logging__resource_runtime, feat_req__logging__resource_performance
   :belongs_to: feat__log_and_trace

   .. needarch::
      :scale: 50
      :align: center

      {{ draw_feature(need(), needs) }}

Dynamic Architecture
--------------------

The feature-level dynamic views capture how ``comp__log``, ``comp__mw_log_backend``,
and ``comp__datarouter`` collaborate across process and safety boundaries for backend
activation, severity filtering and sink routing, and fault isolation.

.. feat_arc_dyn:: On-Demand Backend Activation
   :id: feat_arc_dyn__logging__backend_activation
   :security: NO
   :safety: QM
   :status: valid
   :version: 1
   :belongs_to: feat__log_and_trace
   :fulfils: feat_req__logging__config_on_demand

   Two-step on-demand sink selection: linked backends register their factories in the
   static backend table before ``main()``, and on first log use ``comp__log`` loads the
   logging configuration (Global config + Local/env config, merge; kConsole if no config
   found; Defaults if config is unparsable) to instantiate only the configured ``LogMode``
   backends (composing multiple sinks if requested, or falling back to console if a
   requested backend is not linked).

   .. uml:: _assets/feat_backend_activation_sequence.puml

.. feat_arc_dyn:: Log Severity Filtering and Multi-Sink Routing
   :id: feat_arc_dyn__logging__filtering_and_routing
   :security: NO
   :safety: QM
   :status: valid
   :version: 1
   :belongs_to: feat__log_and_trace
   :fulfils: feat_req__logging__severity_levels, feat_req__logging__filtering_log_levels, feat_req__logging__log_sinks_console, feat_req__logging__log_sinks_network, feat_req__logging__compat_dlt, feat_req__logging__resource_performance

   End-to-end log call across feature components: an application emits a log entry with
   a severity level through ``comp__log``; ``comp__mw_log_backend`` performs recorder-side early
   filtering (returning immediately with no serialization when the level is disabled) and
   routes active records to enabled sinks — console (``stdout``) / native system logger
   (``syslog(3)`` or ``slogger2``) and/or the remote DLT shared-memory ring buffer. For
   remote DLT, ``comp__datarouter`` first enforces a per-application throughput quota
   (session-level circuit breaker), then filters by per-(AppId, CtxId) severity threshold,
   routes accepted records to assigned channels, and applies a per-channel severity
   threshold before transmitting DLT packets over UDP multicast.

   .. uml:: _assets/feat_log_filtering_and_routing_sequence.puml

.. feat_arc_dyn:: Error Isolation and ASIL-B / QM Fault Containment
   :id: feat_arc_dyn__logging__error_isolation
   :security: YES
   :safety: ASIL_B
   :status: valid
   :version: 1
   :belongs_to: feat__log_and_trace
   :fulfils: feat_req__logging__error_handling_isolation, feat_req__logging__asil_support, feat_req__logging__resource_runtime

   Feature-level fault containment ensuring logging errors never disrupt user
   applications: invalid configuration or unavailable backends degrade gracefully without
   exceptions or signal handlers; runtime slot or buffer exhaustion drops log records
   non-blockingly from pre-allocated bounded memory; and the QM ``comp__datarouter``
   process accesses per-application shared memory read-only with non-blocking acquire
   notifications and watchdog teardown so daemon or peer-client faults cannot interfere
   with ASIL-B applications.

   .. uml:: _assets/feat_error_isolation_sequence.puml

Logical Interfaces
------------------

The logical interfaces of the feature are defined in the `logical interfaces` section of the feature documentation in the project repository.

See `SCORE Features <https://eclipse-score.github.io/score/main/features/index.html>`_ for more information.

Used Components
---------------

The components used by the feature are defined in the `components` section of the module documentation.

.. needextend:: c.this_doc() and (type == "feat_arc_sta" or type == "feat_arc_dyn")
   :+tags: logging
