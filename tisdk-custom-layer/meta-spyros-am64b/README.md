# meta-spyros-am64b

This repository contains the custom Yocto/OpenEmbedded layer used for the **TI AM64B Sitara** platform.

The layer contains custom recipes, kernel modifications, BSP-related components, and application support developed for the AM64B-based system.

## Layer Contents

The current layer contains:

* **BSP / embedded firmware**

  * `recipes-bsp/embedded-firmware/`
  * Embedded firmware components used by the AM64B system.

* **Kernel**

  * `recipes-kernel/linux/`
  * Linux kernel configuration and customizations for the AM64B platform.

* **Movement tracker**

  * `recipes-kernel/movement-tracker/`
  * Recipe and source files related to the movement-tracking component.

* **Wi-Fi application**

  * `recipes-example/wifi-connect/`
  * Custom C/C++ Wi-Fi application used for controlling and communicating with the AM64B Wi-Fi subsystem.

## Dependencies

This layer is intended to be used with the TI Processor SDK / Arago Yocto environment for the AM64B platform.

The layer currently depends on the standard OpenEmbedded/Yocto `core` layer and the TI/Arago layers provided by the Processor SDK.

The exact dependency versions and branches should match the Processor SDK release used to build the system.

## Adding the Layer

From the Yocto build directory, add the layer with:

```bash
bitbake-layers add-layer ../sources/meta-spyros-am64b
```

Alternatively, add the layer manually to `conf/bblayers.conf`:

```bitbake
BBLAYERS += "${TOPDIR}/../sources/meta-spyros-am64b"
```

Verify that the layer has been added:

```bash
bitbake-layers show-layers
```

You should see:

```text
meta-spyros-am64b
```

## Layer Configuration

The layer is defined in:

```text
conf/layer.conf
```

The layer collection name is:

```text
meta-spyros-am64b
```

and the layer priority is configured in `layer.conf`.

## Building

After adding the layer, individual recipes can be built with:

```bash
bitbake <recipe-name>
```

For example:

```bash
bitbake wifi-connect
```

The layer can also be included in a complete image build through the image configuration.

## Directory Structure

```text
meta-spyros-am64b/
├── conf/
│   └── layer.conf
├── recipes-bsp/
│   └── embedded-firmware/
├── recipes-example/
│   └── wifi-connect/
├── recipes-kernel/
│   ├── linux/
│   └── movement-tracker/
├── COPYING.MIT
├── README.md
├── linux-search-notes.md
└── notes.txt
```

## Development

This layer is under active development for the AM64B platform.

New applications, kernel modifications, firmware components, and board-specific functionality should be added as appropriate OpenEmbedded recipes within this layer.

When adding a new component, keep source code and recipe-specific files inside the appropriate `recipes-*` directory.

## Patches

This is a project-specific development layer rather than an upstream OpenEmbedded layer.

Patches and changes should therefore be submitted through the project's Git repository using normal Git commits and pull requests.

## Maintainer

**Spyros / Blek**

This layer is maintained as part of the AM64B embedded Linux development project.
