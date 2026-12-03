# Realtek's Matter Solution

- [Introduction ameba-matter](#introduction-ameba-matter)
- [Ameba RTOS Matter Repo Integration](#ameba-rtos-matter-repo-integration)
- [Supported Integrated Circuits (ICs)](#supported-integrated-circuits-ics)
- [Documentation](#documentation)
- [Release History](#release-history)
- [Important Notice](#important-notice)
- [Directory Structure Overview](#directory-structure-overview)

## Introduction ameba-matter

Welcome to the `ameba-rtos-matter` repository, your go-to resource for Realtek's Matter Solution. This repository is designed to provide a standardized interface for integrating Realtek's Matter Solution into embedded systems. By offering a unified and adaptable framework, `ameba-rtos-matter` simplifies the process of implementing Matter-compliant devices. Whether you're a developer, manufacturer, or researcher, this repository equips you with the tools and documentation needed to seamlessly integrate Matter into your projects.

## Ameba RTOS Matter Repo Integration

Learn how to integrate Realtek's Matter solution with the Ameba RTOS platform. Explore the integration details [here](docs/ameba_matter_integration.md)

## Important Notice

Please read the [Important Notice](docs/matter_important_notice.md) for important updates and announcements.

## Supported Integrated Circuits (ICs)

Feel free to explore our curated list of supported ICs below to find the best match for your project.

| Chip      |       Matter Support       | Supported SDK Branch |
|:--------- |:--------------------------:|:--------------------:|
| RTL8720C  |![alt text][supported]      | main, release/*      |
| RTL872xD  |![alt text][supported]      | main, release/*      |
| RTL8721Dx |![alt text][supported]      | ameba-rtos/release/* |
| RTL8726E  |![alt text][supported]      | ameba-rtos/release/* |
| RTL8720E  |![alt text][supported]      | ameba-rtos/release/* |
| RTL8713E  |![alt text][supported]      | ameba-rtos/release/* |
| RTL8710E  |![alt text][supported]      | ameba-rtos/release/* |
| RTL8730E  |![alt text][supported]      | ameba-rtos/release/* |
| RTL8721F  |![alt text][supported]      | ameba-rtos/release/* |
| RTL8720F  |![alt text][supported]      | ameba-rtos/release/* |

> [!NOTE]
> Matter version support depends on the Ameba-RTOS SDK. Each IC supports the Matter version in which it was first introduced and all subsequent versions.
> For example, an IC introduced in Matter v1.5 supports v1.5 and above, while an IC introduced in v1.6.1 supports v1.6.1 and above.

> [supported]: https://img.shields.io/badge/supported-brightgreen
> [not-supported]: https://img.shields.io/badge/not%20supported-lightgrey
> [wip]: https://img.shields.io/badge/work%20in%20progress-blue

## Documentation

1. [General Guide](docs/matter_general_guide.md) - A comprehensive overview of Matter integration and usage.

2. [Building Guide](docs/matter_building_guide.md) - Detailed instructions and guidelines for building Matter-compliant devices using the Ameba Matter solutions.

3. [Supported Device Types](docs/ameba_supported_device_types.md) - Comprehensive list detailing the types of devices compatible with Ameba Matter.

4. [AT Command Guide](docs/matter_device_at_commands.md) - AT commands for Matter.

5. [Commissioning and Control](docs/matter_commissioning_and_control_guide.md) - Focuses on commissioning procedures and control mechanisms within the Ameba Matter ecosystem.

6. [Matter Certification Guide](docs/matter_certification_guide.md) - Guide for Matter Certification.

7. [Factory Data Guide](tools/factorydata/README.md) - Information about Matter factory data.

8. [OTA Guide](tools/ota/README.md) - Guide for Over-The-Air (OTA) updates in Matter implementations.

9. [Tools Guide](docs/matter_tools_guide.md) - Overview of tools available for Matter development.

## Release History

Each Matter release is supported by a fixed combination of the ameba-rtos SDK, the ameba-rtos-matter repository, and the connectedhomeip stack. Select the combination that matches your target Matter version. Mixing branches across different versions is not supported.

Matter publishes multiple point releases within each release line, and each point release has its own connectedhomeip branch. It is recommended to always build against the latest point release in the target release line.

| Matter version | connectedhomeip branch | ameba-rtos-matter branch  |
|----------------|------------------------|---------------------------|
| v1.6.1         | v1.6.1-branch          | ameba-rtos/release/v1.6.1 |
| v1.6           | v1.6-branch            | ameba-rtos/release/v1.6   |
| v1.5           | v1.5-branch            | ameba-rtos/release/v1.5   |
| v1.4.2         | v1.4.2-branch          | ameba-rtos/release/v1.4   |
| v1.4           | v1.4-branch            | ameba-rtos/release/v1.4   |
| v1.3           | v1.4-branch            | ameba-rtos/release/v1.3   |

> [!NOTE]
> The build system varies by SDK generation. ameba-rtos v1.0 uses GNU Make, while v1.1 and later use CMake. Refer to [Building the Project](docs/matter_building_guide.md) for the build commands corresponding to each version.

> [!NOTE]
> Matter support for Ameba RTOS v1.0 and v1.1 is provided by Realtek. Please contact Realtek for further information and support. Starting from Ameba RTOS v1.2, Matter support is available in the public GitHub repository [Ameba-AIoT/ameba-rtos](https://github.com/Ameba-AIoT/ameba-rtos).

## Directory Structure Overview

The directory structure is organized to facilitate development, documentation, and tooling for Matter integration on embedded systems.

| Directory    | Description                                                                                                    |
|--------------|----------------------------------------------------------------------------------------------------------------|
|  api         | Essential functions for interfacing with Matter, including device status checks and information retrieval such as vendor ID and product ID. |
|  docs        | Documentation files, including guides, references, and API documentation for Matter integration with the Ameba SDK. |
|  drivers     | Device-specific drivers enabling smooth operation of Matter devices with the Ameba SDK, tailored to each device type's requirements. |
|  common      | Common code for Matter functionalities in the Ameba SDK, covering Bluetooth, Wi-Fi, time management, and data storage. Includes configuration headers for easy project integration. |
|  core        | Fundamental code for powering Matter in the Ameba SDK's Porting Layer, providing the foundation for seamless integration. |
|  examples    | Code snippets and projects demonstrating Matter device usage in the Ameba SDK, organized into subfolders for various device types. |
|  project     | Makefiles and compilation scripts for Matter libraries within the Ameba SDK, categorized by different chip builds for various device types. |
|  tools       | Tools and utilities for development, testing, and deployment in the context of Matter integration with the Ameba SDK. |
