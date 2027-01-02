"""Generate offline borders from Natural Earth ne_50m_admin_0_countries.geojson.
Source blob 9d99f26dc470fcdbd08b062c813005acbdf73ccb (nvkelso/natural-earth-vector).
Usage: python3 scripts/europe.py input.geojson > world.txt
"""
import sys,json,base64
from collections import defaultdict

def select(features):
    for f in features:
        p,g=f['properties'],f['geometry']
        code=p['ADM0_A3']
        polygons=[g['coordinates']] if g['type']=='Polygon' else g['coordinates']
        yield code,[a[0] for a in polygons]

# Simplify shared edges once. Split at junctions to keep borders aligned.
def simplify(line):
    if len(line)<=2:
        return line
    x,y=line[0]
    dx,dy=line[-1][0]-x,line[-1][1]-y
    length=dx*dx+dy*dy
    best,at=0,0
    for i,(u,v) in enumerate(line[1:-1],1):
        a,b=u-x,v-y
        k=max(0,min(1,(a*dx+b*dy)/length)) if length else 0
        dist=(a-k*dx)**2+(b-k*dy)**2
        if dist>best:
            best,at=dist,i
    if best<=0.018**2:
        return [line[0],line[-1]]
    return simplify(line[:at+1])[:-1]+simplify(line[at:])

def encode(data):
    adjacent=defaultdict(set)
    edges=set()
    czech=set()
    for code,rings in data:
        for ring in rings:
            for a,b in zip(ring,ring[1:]):
                a,b=tuple(a),tuple(b)
                if a==b:
                    continue
                adjacent[a].add(b)
                adjacent[b].add(a)
                edges.add(tuple(sorted((a,b))))
                if code=="CZE":
                    czech.add(tuple(sorted((a,b))))
    # The existing Czech outline is drawn separately at 1:10m.
    for a,b in czech:
        adjacent[a].remove(b)
        adjacent[b].remove(a)
        edges.remove((a,b))
    buf=bytearray()
    def number(n):
        while n>=128:
            buf.append(128|(n&127))
            n>>=7
        buf.append(n)
    def emit(line):
        pts=simplify(line)
        if len(pts)<4 and line[0]==line[-1]:
            pts=line
        number(len(pts))
        prev=[0,0]
        for point in pts:
            for j in (0,1):
                val=round(point[j]*1000)
                d=val-prev[j]
                number((d<<1)^(d>>31))
                prev[j]=val
    starts=sorted(adjacent,key=lambda p:(len(adjacent[p])==2,p))
    for start in starts:
        for end in sorted(adjacent[start]):
            if tuple(sorted((start,end))) not in edges:
                continue
            line=[start]
            while True:
                edges.remove(tuple(sorted((line[-1],end))))
                line.append(end)
                if end==start or len(adjacent[end])!=2:
                    break
                end=next(iter(adjacent[end]-{line[-2]}))
            emit(line)
    assert not edges
    return base64.b64encode(buf).decode()

if __name__=='__main__':
    with open(sys.argv[1]) as f:
        print(encode(select(json.load(f)['features'])))
    # Optional second input: ne_50m_populated_places_simple.geojson
    # Natural Earth blob 3fad8f0038ba95c7758800f3f3c148418e7c76d1
    if len(sys.argv)>2:
        def props(path):
            with open(path) as src:
                return [f['properties'] for f in json.load(src)['features']]
        states=[[p['NAME_EN'],round(p['LABEL_X'],3),round(p['LABEL_Y'],3),p['LABELRANK'],p['ISO_A2']] for p in props(sys.argv[1])]
        cities=[[p['name'],round(p['longitude'],3),round(p['latitude'],3),p['scalerank']] for p in props(sys.argv[2]) if p['adm0cap']]
        for layer in (states,cities):
            layer.sort(key=lambda p:p[3])
        print(json.dumps([states,cities],ensure_ascii=False,separators=(',',':')))
