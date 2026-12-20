---
generator: doxide
---


# BronzeCoreMacro

**`struct BronzeCoreMacro`**

An exact, case-sensitive macro. All strings are immutable UTF-8.


## Variables

| Name | Description |
| ---- | ----------- |
| [trigger](#trigger) | Exact composed NFC or raw keys. |
| [replacement](#replacement) | Borrowed verbatim; may be empty.  |
| [nfd](#nfd) | Optional replacement for NFD callers. |
| [flags](#flags) | AUTO, EXPLICIT, or both; optionally RAW.  |

## Variable Details

### flags<a name="flags"></a>

> **`unsigned flags`**
>
> AUTO, EXPLICIT, or both; optionally RAW.
>

### nfd<a name="nfd"></a>

> **`const char* nfd`**
>
> Optional replacement for NFD callers.
>

### replacement<a name="replacement"></a>

> **`const char* replacement`**
>
> Borrowed verbatim; may be empty.
>

### trigger<a name="trigger"></a>

> **`const char* trigger`**
>
> Exact composed NFC or raw keys.
>
