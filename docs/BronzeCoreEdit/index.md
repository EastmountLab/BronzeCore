---
generator: doxide
---


# BronzeCoreEdit

**`struct BronzeCoreEdit`**

Edit delta returned by the edit API.


## Variables

| Name | Description |
| ---- | ----------- |
| [delete_chars](#delete_chars) | Units to delete, in the configured unit. |
| [insert_bytes](#insert_bytes) | UTF-8 bytes to insert. |
| [boundary](#boundary) | Non-zero when the state boundary was reached. |

## Variable Details

### boundary<a name="boundary"></a>

> **`int boundary`**
> 
> Non-zero when the state boundary was reached.
> 

### delete_chars<a name="delete_chars"></a>

> **`size_t delete_chars`**
> 
> Units to delete, in the configured unit.
> 

### insert_bytes<a name="insert_bytes"></a>

> **`size_t insert_bytes`**
> 
> UTF-8 bytes to insert.
> 

