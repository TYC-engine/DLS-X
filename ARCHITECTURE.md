# DLS-X Architecture

## Overview

DLS-X is a digital logic circuit simulator designed to provide a visual environment for building, testing and experimenting with digital hardware.

The architecture is intended to support everything from individual logic gates to complete programmable processors.

## Core Systems

### 1. Circuit Engine

The Circuit Engine is responsible for managing and simulating digital circuits.

Responsibilities:
- Component management.
- Input and output processing.
- Signal propagation.
- Connection management.
- Circuit state updates.

### 2. Component System

Components are the fundamental building blocks of every circuit.

Supported components include:

| Component | Function |
|---|---|
| AND | Logical conjunction |
| NAND | Inverted conjunction |
| OR | Logical disjunction |
| NOR | Inverted disjunction |
| XOR | Exclusive OR |
| XNOR | Inverted XOR |
| NOT | Logical inversion |
| DFF | D Flip-Flop |
| TFF | T Flip-Flop |
| CLOCK | Clock generation |
| Decoder | 8 → 1.8 decoding |

### 3. Connection System

Connections allow components to exchange digital signals.

Connection rules:
- Connections start at output points.
- Connections end at input points.
- Signal direction is output → input.
- Invalid connections must be rejected.

### 4. Transistor Visualization

DLS-X aims to provide transistor-level visualization.

Users will be able to inspect how higher-level digital components are constructed from lower-level electronic elements.

### 5. Project System

Projects contain circuit diagrams and their associated data.

Planned capabilities:
- Multiple diagrams per project.
- Saving and loading.
- Circuit organization.
- Component configuration.
- Diagram visualization.

### 6. Memory System

Memory simulation is part of the long-term processor development goal.

The architecture aims to support RAM, ROM and EEPROM.

### 7. Modding Architecture

The planned modding system will allow users to extend DLS-X.

**Mod Manager — v1.1**
- Mod loading.
- Mod management.
- Custom modifications.

**Mod Master — v1.5**
- Mod creation workshop.
- Mod development tools.
- Mod organization.

## Processor Development

The long-term objective is to enable users to construct their own processors.

Expected architectural building blocks:

- Registers.
- ALU.
- Control Unit.
- Memory.
- Instruction Set Architecture (ISA).
- BIOS.

## Design Principles

DLS-X follows several architectural principles:

1. Modular component design.
2. Expandable simulation engine.
3. Reusable circuit structures.
4. Visual hardware construction.
5. Extensible project format.
6. Future modding support.

## Future Architecture

The architecture will evolve as new versions introduce more advanced simulation features.

The ultimate goal is a complete environment for designing and programming custom digital computers.

---

**DLS-X — From Transistors to Computing.**
