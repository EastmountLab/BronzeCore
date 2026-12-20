---
generator: doxide
---


# BronzeCoreMergeResult

**`struct BronzeCoreMergeResult`**

Rule counts returned by bronzecore_merge_rules().

Counts are in rules, not bytes.


## Variables

| Name | Description |
| ---- | ----------- |
| [merged_count](#merged_count) | Unique, unambiguous rules. |
| [conflict_count](#conflict_count) | All distinct candidates in conflicting groups. |

## Variable Details

### conflict_count<a name="conflict_count"></a>

> **`size_t conflict_count`**
> 
> All distinct candidates in conflicting groups.
> 

### merged_count<a name="merged_count"></a>

> **`size_t merged_count`**
> 
> Unique, unambiguous rules.
> 

