import json, pathlib, sys
root=pathlib.Path(__file__).resolve().parent
def reviews():
    rows={}
    for variant in ('luna','terra','sol'):
        for part in (1,2):
            for row in json.loads((root/f'results/reference-{variant}-part{part}.json').read_text())['screens']:
                rows[row['id'],variant]=row
    for path in (root/'results').glob('kilo-*.json'):
        row=json.loads(path.read_text())
        rows[row['id'],path.name.split('-')[1]]=row['result']
    return rows
if __name__=='__main__':
    rows=reviews()
    for sid in sys.argv[1:]:
        print('SCREEN',sid)
        for model in ('luna','terra','sol','0','1','2','3','4'):
            row=rows[sid,model]
            print(model, ' | '.join(f'{key[0]}: '+ ' / '.join(item.values()) for key in ('problems','improvements') for item in row[key]))
