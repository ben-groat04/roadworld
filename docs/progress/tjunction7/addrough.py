import json,sys
# addrough.py <case> <file.json>  : merge one case's rough outline into outlines_rough.json
d=json.load(open('outlines_rough.json')); d[sys.argv[1]]=json.load(open(sys.argv[2])); json.dump(d,open('outlines_rough.json','w'),indent=0)
