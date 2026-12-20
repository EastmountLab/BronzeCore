---
generator: doxide
---


# BronzeCoreLexicon

**`struct BronzeCoreLexicon`**

Caller-owned lookups. Each array is sorted by unsigned UTF-8 bytes:
unique macro triggers and exact NFC spell exceptions. A zero count
permits NULL. Keep both the arrays and strings alive during use.


## Variables

| Name | Description |
| ---- | ----------- |
| [dictionary](#dictionary) | Optional added spell exceptions. |

## Variable Details

### dictionary<a name="dictionary"></a>

> **`const BronzeCoreDictionary* dictionary`**
>
> Optional added spell exceptions.
>
