# Read a signed offer adjustment

Use [the example build instructions](../README.md) with `D2RLDataTablesSamplePlugin`.
Install `d2rl-data-tables-sample.dll` and start D2RLoader 1.4.2 with the RotW tables.
The plugin supplies `offers.txt` from `OfferTableText` in
[the sample source](data_tables_sample_plugin.cpp). No separate table file is needed.

Each packed row has a four-byte item code, an unsigned 32-bit price and a signed
16-bit adjustment. `ColumnType::Int16` accepts `-2` in the first row. The plugin
logs the values it reads with `copyRows` after the tables load:

```text
Custom offers table copied 2 row(s); first item is r01 for 3 with adjustment -2.
```

Compare this line after compilation and after a restart with the same cached BIN.
It checks the copied value. The line alone does not identify which source the loader used.
