"""Map-local coordinates, north positive Y in tiles, one tile is 240 cm."""
from collections import deque
SHIFT=50
# Intentional openings. The first and last have a walk-around, the middle one
# has an outside ledge for players who prefer to avoid jumping.
GAPS={(x,29) for x in range(-8,-5)} | {(0,y) for y in range(34,37)} | {(x,52) for x in range(-6,-3)}
PITS={(-9,34),(-8,34),(7,45),(8,45),(7,46),(-7,58),(4,68),(5,68)}
OPEN=GAPS|PITS
# Route labels and local patrol offsets are also used by the editor assembly.
SITES=[
 ('West',-7.69,7.26,0),('East',8.414,11.58,0),('Basin',-8.53,14.8,1),
 ('Overlook',-10.5,29.5,0),('Hatchery',-6,35,1),('Spillway',6,35,0),
 ('Funnel',7,40,1),('Gallery',3,47,0),('Shelf',-1.5,53.1,1),
 ('Burrow',-4.5,58,1),('Veil',7.9,63,0),('Guard',0,68,1)]
# Wider silk on the first and last detours. Spillway's southern bend is open.
# Values are centre x/y, artwork, yaw and width.
DETOURS={
    'Overlook':(-10.5,28.35,'Veil',0,2.12),
    'Shelf':(-1.5,51.45,'Torn',0,2.24),
}
# Sand origins are beneath rock shelves on the back or side walls.
FALLS=[(2,7.96),(-6,14.97),(7,12.96),(-4,24.99),(-8,36.99),(3,35.96),
       (8,48.96),(-2,47.95),(-5,59.95),(4,59.99),(2,69.98),(-5,74.96)]
def expand(cells,room):
    # Keep the entrance, lower gorge and the original boss room.
    end={(x,y+SHIFT) for x,y in cells if y>=21}
    cells.difference_update({p for p in cells if p[1]>=21})
    cells.update(end)
    for r in [
        (-1,21,1,23),(-3,22,2,25),(-7,23,-2,25),(-8,24,-6,34),
        (-11,26,-8,27),(-11,27,-10,31),(-10,31,-7,32),(-10,32,-4,37),
        (-5,34,7,36),(-3,31,-2,34),(-2,31,2,32),(2,31,3,34),
        (5,33,9,37),(6,38,8,44),(5,43,10,49),
        (-5,46,5,48),(-7,45,-3,49),(-6,49,-4,57),
        (-4,50,-1,50),(-2,51,-1,54),(-4,54,-2,55),(-4,56,-2,56),
        (-9,56,-3,60),(-4,58,8,60),(-1,60,1,68),(7,60,9,67),
        (-2,66,8,70),(6,66,9,68),(7,62,11,64),(-3,62,-2,63)]:
        room(*r)
    # Two east spurs double back south into dry alcoves. Their centres stay
    # empty for optional chests. The west gallery links Shelf to Burrow.
    for r in [(9,34,13,36),(12,28,14,35),(11,26,14,29),
              (8,58,14,60),(12,53,14,58),(10,51,14,54),
              (-13,46,-7,48),(-14,47,-12,57),(-13,56,-8,58)]:
        room(*r)
    for p in [(11,26),(14,26),(10,51),(14,54),(-14,47),(-14,57)]:
        cells.discard(p)
    cells.difference_update(OPEN)
    # Trim a few corners off the broad rooms.
    for p in [(-10,37),(-4,37),(10,43),(10,49),(-9,56),(-9,60),(-7,45),(11,64),(-2,66)]:
        cells.discard(p)
def level(i,j):
    if j<=20:return None
    if j in (21,71):return (0,'UpNorth')
    if j==72:return (0,'UpSouth')
    if j>=73:return (0,'Floor')
    if j<=30:return (1,'Floor')
    if j==31 and -3<=i<11:return (0,'Floor')
    if j==31:return (0,'UpSouth')
    if j<=37:return (0,'Floor')
    if j==38:return (-1,'UpSouth')
    if j<=49:return (-1,'Floor')
    if j<=54:return (-1,'Floor')
    if j==55:return (-1,'UpNorth')
    if j<=60:return (0,'Floor')
    if j==61:return (0,'UpNorth')
    if j<=64:return (1,'Floor')
    if j==65:return (0,'UpSouth')
    return (0,'Floor')
def solve(walk,side=0,jump=True,end=(0,76)):
    available=set(map(tuple,walk))
    queue=deque([[(0,1)]])
    available.discard((0,1))
    while queue:
        path=queue.popleft()
        x,y=path[-1]
        if (x,y)==end:return path
        for dx,dy in [(0,1),(-1,0),(1,0),(0,-1)]:
            p=x+dx,y+dy
            if jump and p in GAPS:p=x+2*dx,y+2*dy
            if p not in available:continue
            if 8<=p[1]<=16 and side*p[0]<0:continue
            available.remove(p)
            queue.append(path+[p])
    raise ValueError(('route blocked',side,jump,end))
def distance(path):
    return sum(abs(x-u)+abs(y-v) for (x,y),(u,v) in zip(path,path[1:]))
