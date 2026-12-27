import re,collections,sys
for n in sys.argv[1:]:
    d=collections.defaultdict(list); t=open(f'out/pc_runs/{n}/{n}.log').read()
    for m in re.finditer(r'\[tm\] (\w+) chosen (\d+) latest (\d+) shows (\d+)',t): d[m[1]].append(tuple(map(int,m.groups()[1:])))
    for k,v in d.items():
        s=[x[2] for x in v]; back=[i for i in range(1,len(s)) if 0<s[i-1]-s[i]<5]
        print(n,k,len(v),'backward',len(back),'jumps',collections.Counter(s[i]-s[i-1] for i in range(1,len(s))).most_common(6))
        if back: print('   ',v[max(0,back[0]-6):back[0]+6])
    print(n,'errors',len(re.findall(r'\[(?:error|critical)\]',t)))
