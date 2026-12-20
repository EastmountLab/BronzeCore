---
generator: doxide
---


# BronzeCoreSegmentState

**`struct BronzeCoreSegmentState`**

Caller-owned zero-initialized run; snapshot via bronzecore_segment_keys
or commit and clear via bronzecore_segment_flush.


## Variables

| Name | Description |
| ---- | ----------- |
| [visible](#visible) | Cached edit view. |

## Variable Details

### visible<a name="visible"></a>

> **`char visible[BRONZECORE_SEGMENT_OUTPUT_CAPACITY]`**
>
> Cached edit view.
>
