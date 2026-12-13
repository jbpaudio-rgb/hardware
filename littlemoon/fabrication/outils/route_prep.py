# net classes + DSN export for Freerouting
import pcbnew, sys
src, dsn = sys.argv[1], sys.argv[2]
b = pcbnew.LoadBoard(src)
ns = b.GetDesignSettings().m_NetSettings
pwr = pcbnew.NETCLASS("PWR"); pwr.SetTrackWidth(pcbnew.FromMM(0.45)); pwr.SetClearance(pcbnew.FromMM(0.2))
pwr.SetViaDiameter(pcbnew.FromMM(0.8)); pwr.SetViaDrill(pcbnew.FromMM(0.4))
ns.m_NetClasses["PWR"] = pwr
PWR = ["+12V", "-12V", "+5V", "VBUS", "+15R", "-15R", "SW5", "CPX", "3V3", "3V3A", "1V1", "GND"]
for n in PWR:
    ns.m_NetClassPatternAssignments.append(pcbnew.NETCLASS_PATTERN_ASSIGNMENT(pcbnew.EDA_COMBINED_MATCHER(n, pcbnew.CTX_NETCLASS), "PWR")) if hasattr(pcbnew, "NETCLASS_PATTERN_ASSIGNMENT") else None
for n in PWR:
    ni = b.FindNet(n)
    if ni: ni.SetNetClass(pwr)
b.Save(src)
ok = pcbnew.ExportSpecctraDSN(b, dsn)
print("dsn", ok)
