# localize_native.py takes this list only with the modification times of the code it was made from: the same code (its files' sizes), this run's times
import json
import reg_liveness
path, gen = '/svr2007/out/reg_liveness.json', '/svr2007/app/generated'
data = json.load(open(path))
now = reg_liveness.tree_stamp(gen)
sizes = lambda stamp: [row.split(':')[:2] for row in stamp.split('|')]
if sizes(data['stamp']) != sizes(now): raise SystemExit('the kit does not fit: reg_liveness.json is of other code')
data['stamp'] = now
json.dump(data, open(path, 'w'))
if data['gen'] != gen: raise SystemExit('the kit does not fit: reg_liveness.json names another folder')
