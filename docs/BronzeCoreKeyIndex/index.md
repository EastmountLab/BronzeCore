---
generator: doxide
---


# BronzeCoreKeyIndex

**`struct BronzeCoreKeyIndex`**

ASCII trigger index for keymaps with at most 255 rules.

The sorted rule array must remain immutable and alive.


## Variables

| Name | Description |
| ---- | ----------- |
| [rules](#rules) | Rules borrowed from the keymap. |
| [start](#start) | Start offset per ASCII trigger. |

## Variable Details

### rules<a name="rules"></a>

> **`const BronzeCoreRule* rules`**
>
> Rules borrowed from the keymap.
>

### start<a name="start"></a>

> **`BronzeCoreU8 start[129]`**
>
> Start offset per ASCII trigger.
>
