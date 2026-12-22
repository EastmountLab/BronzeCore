---
generator: doxide
---


# BronzeCoreSegmentResult

**`struct BronzeCoreSegmentResult`**

Segmentation status, output size and syllable count.


## Variables

| Name | Description |
| ---- | ----------- |
| [output_bytes](#output_bytes) | Required bytes excluding the NUL, also on NO_SPACE. |
| [syllables](#syllables) | Zero if no unique partition was found. |

## Variable Details

### output_bytes<a name="output_bytes"></a>

> **`size_t output_bytes`**
>
> Required bytes excluding the NUL, also on NO_SPACE.
>

### syllables<a name="syllables"></a>

> **`size_t syllables`**
>
> Zero if no unique partition was found.
>
