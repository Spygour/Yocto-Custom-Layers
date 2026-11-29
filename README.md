# Embedded Linux & Yocto Projects

This repository contains custom Yocto/OpenEmbedded layers developed for different embedded hardware platforms.

It is organized into two main directories, each targeting a different hardware ecosystem:

- **`amdsdk-custom-layer`** – Custom Yocto layer for AMD/Xilinx platforms, primarily targeting the Zybo Z7-10 development board.
- **`tisdk-custom-layer`** – Custom Yocto layer for Texas Instruments platforms, targeting the AM64B Starter Kit.

The layers contain board-specific configurations, custom recipes, applications, and system-level modifications developed for embedded Linux projects.

---

## Repository Structure

```text
.
├── amdsdk-custom-layer/
│   └── ...
│
├── tisdk-custom-layer/
│   └── ...
│
└── README.md
```

---

## 1. AMD/Xilinx Custom Layer

### `amdsdk-custom-layer`

Custom Yocto/OpenEmbedded layer for AMD/Xilinx embedded platforms.

**Target hardware:**

- Zybo Z7-10 (Zynq-7000 SoC)

# Embedded Linux & Yocto Projects

This repository contains custom Yocto/OpenEmbedded layers developed for different embedded hardware platforms.

It is organized into two main directories, each targeting a different hardware ecosystem:

- **`amdsdk-custom-layer`** – Custom Yocto layer for AMD/Xilinx platforms, primarily targeting the Zybo Z7-10 development board.
- **`tisdk-custom-layer`** – Custom Yocto layer for Texas Instruments platforms, targeting the AM64B Starter Kit.

The layers contain board-specific configurations, custom recipes, applications, and system-level modifications developed for embedded Linux projects.

---

## Repository Structure

```text
.
├── amdsdk-custom-layer/
│   └── ...
│
├── tisdk-custom-layer/
│   └── ...
│
└── README.md
```

---

## 1. AMD/Xilinx Custom Layer

### `amdsdk-custom-layer`

Custom Yocto/OpenEmbedded layer for AMD/Xilinx embedded platforms.

**Target hardware:**

- Zybo Z7-10 (Zynq-7000 SoC)

**Purpose:**

Contains custom Yocto recipes, configurations, and application integrations for projects running on the Zybo Z7-10 platform.

The layer is intended to support the development and integration of embedded Linux applications and hardware-specific functionality.

---

## 2. Texas Instruments Custom Layer

### `tisdk-custom-layer`

Custom Yocto/OpenEmbedded layer for Texas Instruments Sitara platforms.

**Target hardware:**

- AM64B Starter Kit

**Purpose:**

Contains custom Yocto recipes, configurations, and application integrations for the AM64B platform.

The layer supports embedded Linux development using the Texas Instruments Processor SDK (TI-SDK), including custom applications and hardware-related functionality.

---

## Development Environment

The projects are based on the Yocto Project and OpenEmbedded build system, using vendor-specific SDKs and BSP layers.

- **AMD/Xilinx:** AMD Embedded Development Framework / Yocto-based SDK.
- **Texas Instruments:** Processor SDK Linux (TI-SDK).

Build environments and dependencies are specific to each target platform.

---

## Notes

- Each custom layer is maintained independently.
- Vendor-provided BSP and SDK layers are external dependencies and are not necessarily included in this repository.
- Build directories, generated images, temporary files, and other build artifacts should not be committed.
- Refer to the individual layer configurations and documentation for project-specific build instructions.

---

## License

See individual layer metadata and project files for applicable licensing information.**Purpose:**

Contains custom Yocto recipes, configurations, and application integrations for projects running on the Zybo Z7-10 platform.

The layer is intended to support the development and integration of embedded Linux applications and hardware-specific functionality.

---

## 2. Texas Instruments Custom Layer

### `tisdk-custom-layer`

Custom Yocto/OpenEmbedded layer for Texas Instruments Sitara platforms.

**Target hardware:**

- AM64B Starter Kit

**Purpose:**

Contains custom Yocto recipes, configurations, and application integrations for the AM64B platform.

The layer supports embedded Linux development using the Texas Instruments Processor SDK (TI-SDK), including custom applications and hardware-related functionality.

---

## Development Environment

The projects are based on the Yocto Project and OpenEmbedded build system, using vendor-specific SDKs and BSP layers.

- **AMD/Xilinx:** AMD Embedded Development Framework / Yocto-based SDK.
- **Texas Instruments:** Processor SDK Linux (TI-SDK).

Build environments and dependencies are specific to each target platform.

---

## Notes

- Each custom layer is maintained independently.
- Vendor-provided BSP and SDK layers are external dependencies and are not necessarily included in this repository.
- Build directories, generated images, temporary files, and other build artifacts should not be committed.
- Refer to the individual layer configurations and documentation for project-specific build instructions.

---

## License

See individual layer metadata and project files for applicable licensing information.
