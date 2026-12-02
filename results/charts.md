# AFRM test results

1596 of 12010 tests failed.

## Figure X: Failed tests by cause

```mermaid

xychart-beta
    title "Failed tests by cause (1596 of 12010 tests failed)"
    x-axis "Cause" ["P1", "P2", "P3", "P4", "P5", "P6", "status differs"]
    y-axis "Failed tests" 0 --> 1756
    bar [0, 0, 0, 0, 0, 1596, 1]
```

P1 required fuel positive, P2 required = trip x 1.05 + reserve, P3 more distance needs more fuel, P4 headwind adds fuel, P5 heading +360 gives same result, P6 VALID only when fuel on board >= required.

## Figure Y: Failed tests by aircraft preset

```mermaid
xychart-beta
    title "Failed tests by aircraft preset"
    x-axis "Aircraft preset" ["SIM-001", "SIM-002", "SIM-003", "SIM-004"]
    y-axis "Failed tests" 0 --> 1756
    bar [0, 0, 1596, 0]
```
