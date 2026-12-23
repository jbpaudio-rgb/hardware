import pcbnew,sys,re,collections
b=pcbnew.LoadBoard(sys.argv[1]); pcbnew.WriteDRCReport(b,'drc.rpt',pcbnew.EDA_UNITS_MILLIMETRES,False)
t=open('drc.rpt').read(); c=collections.Counter(re.findall(r'^\[(\w+)\]',t,re.M)); print(c)
for m in re.findall(r'^\[(courtyards_overlap|pth_inside_courtyard|npth_inside_courtyard|shorting_items|clearance|copper_edge_clearance|hole_\w+|tracks_crossing|malformed_courtyard)\]:(.*?)(?=^\[|^\*\*)',t,re.M|re.S)[:14]: print(m[0],' / '.join(re.findall(r'@\([^)]*\): (.*)',m[1])))
