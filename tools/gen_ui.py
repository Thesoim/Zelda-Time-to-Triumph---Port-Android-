from PIL import Image, ImageDraw
import math
NAVY=(0,0,112,255); GH=(255,228,128,255); G=(224,168,0,255); GD=(152,98,10,255)
IN=(8,16,104,255); INL=(24,44,170,255); PIN=(70,100,235,255); W=(248,248,248,255)
def circle_plate(sz,pressed):
    im=Image.new('RGBA',(sz,sz),(0,0,0,0)); px=im.load(); c=(sz-1)/2.0; R=sz/2.0
    for y in range(sz):
        for x in range(sz):
            d=math.hypot(x-c,y-c)
            if d<=R-0.3: px[x,y]=NAVY
            if d<=R-1.3: px[x,y]=GD if pressed else G
            if d<=R-1.3 and (x-c)+(y-c)<-R*0.55 and d>R-3.2 and not pressed: px[x,y]=GH
            if d<=R-3.3: px[x,y]=NAVY
            if d<=R-4.3: px[x,y]=PIN if pressed else IN
            if d<=R-4.3 and not pressed and (x-c)+(y-c)<-R*0.5 and d>R-7: px[x,y]=INL
    return im
def rect_plate(w,h,pressed,r=4):
    im=Image.new('RGBA',(w,h),(0,0,0,0)); d=ImageDraw.Draw(im)
    d.rounded_rectangle([0,0,w-1,h-1],radius=r,fill=NAVY)
    d.rounded_rectangle([1,1,w-2,h-2],radius=r-1,fill=GD if pressed else G)
    if not pressed: d.line([(3,1),(w-4,1)],fill=GH)
    d.rounded_rectangle([3,3,w-4,h-4],radius=max(r-2,1),fill=NAVY)
    d.rounded_rectangle([4,4,w-5,h-5],radius=max(r-3,1),fill=PIN if pressed else IN)
    return im
def stick_base(sz):
    im=Image.new('RGBA',(sz,sz),(0,0,0,0)); px=im.load(); c=(sz-1)/2.0; R=sz/2.0
    for y in range(sz):
        for x in range(sz):
            d=math.hypot(x-c,y-c)
            if d<=R-0.3: px[x,y]=NAVY
            if d<=R-1.3: px[x,y]=GD
            if d<=R-3.3: px[x,y]=NAVY
            if d<=R-4.3: px[x,y]=IN
    d=ImageDraw.Draw(im)
    for (dx,dy) in ((0,-1),(0,1),(-1,0),(1,0)):
        cx=c+dx*(R-9); cy=c+dy*(R-9)
        if dx==0: pts=[(cx,cy+dy*3),(cx-4,cy-dy*3),(cx+4,cy-dy*3)]
        else: pts=[(cx+dx*3,cy),(cx-dx*3,cy-4),(cx-dx*3,cy+4)]
        d.polygon(pts,fill=G,outline=NAVY)
    return im
ICONS={
'sword':["............wwww..","...........wwwww..","..........wwwww...",".........wwwww....","........wwwww.....",".......wwwww......","..y...wwwww.......","...y.wwwww........","....ywwww.........",".....yyw..........","....yyyy..........","...oyy.yy.........","..oo..............",".oo..............."],
'hand':["................",".......w........","......www.......","......www.w.....",".w....www.ww....",".ww...wwwwww....","..ww..wwwwwww...","..wwwwwwwwwww...","...wwwwwwwwww...","....wwwwwwwww...",".....wwwwwww....","......wwwww.....","......wwwww....."],
'bubble':["................","..wwwwwwwwwwww..",".wwwwwwwwwwwwww.",".wwwwwwwwwwwwww.",".wwkkwwkkwwkkww.",".wwkkwwkkwwkkww.",".wwwwwwwwwwwwww.",".wwwwwwwwwwwwww.","..wwwwwwwwwwww..","...wwwww........","....www.........",".....w.........."],
'bomb':["..........y.....",".........yy.....","........oy......",".......oo.......","....kkkkk.......","...kkkkkkk......","..kkwkkkkkk.....","..kwwkkkkkk.....","..kkkkkkkkk.....","..kkkkkkkkk.....","..kkkkkkkkk.....","...kkkkkkk......","....kkkkk......."],
'map':["..yyyyyyyyyyyy..",".yywwwwwwwwwwyy.",".ywwwwwwwwwwwwy.",".ywwwrwwwwrwwwy.",".ywwwwrwwrwwwwy.",".ywwwwwrrwwwwwy.",".ywwwwrwwrwwwwy.",".ywwwrwwwwrwwwy.",".ywwwwwwwwwwwwy.",".yywwwwwwwwwwyy.","..yyyyyyyyyyyy.."],
'boot':["......ooo.......","......ooo.......","......ooo.......","......ooo.......","......ooo.......","......ooooo.....","......ooooooo...","...bb.oooooooo..","..bbb.oooooooo..",".bbbbbyyyyyyyy..","..bbb...........",],
'pause':["................","...www....www...","...www....www...","...www....www...","...www....www...","...www....www...","...www....www...","...www....www...","...www....www...","...www....www...","...www....www..."],
'help':["....wwwwww......","...wwwwwwww.....","...ww....www....",".........www....","........www.....",".......www......","......www.......","......www.......","................","......www.......","......www......."],
'bag':["................","..oooooooooooo..",".oooooooooooooo.",".oyyyyyyyyyyyyo.",".ooooooyyooooooo",".ooooooyyoooooo.",".oooooooooooooo.",".oooooooooooooo.","..oooooooooooo..",],
'skull':["....wwwwwwww....","...wwwwwwwwww...","..wwwwwwwwwwww..","..wwkkwwwwkkww..","..wwkkwwwwkkww..","..wwwwwwwwwwww..","...wwwwkkwwww...","....wwwwwwww....","....wkwkwkwkw...","....wwwwwwww...."],
'fish':["................","................","....bbbb........","..bbbbbbbb...b..",".bbwkbbbbbbbbbb.","..bbbbbbbb...b..","....bbbb........"],
'sack':["......ww.ww.....",".......www......",".....yyyyyyy....","....yyyyyyyyy...","...yyyyyyyyyyy..","..yyyyyoyyyyyy..","..yyyyyooyyyyy..","..yyyyyoyyyyyy..","..yyyyyyyyyyyy..","...yyyyyyyyyy..."],
'eye':["................","................","....wwwwwwww....","..wwwwkkkkwwww..",".wwwwkkbbkkwwww.",".wwwwkkbbkkwwww.","..wwwwkkkkwwww..","....wwwwwwww...."],
'gear':[".......ww.......","..ww..wwww..ww..","..wwwwwwwwwwww..","...wwwwwwwwww...","..wwwww..wwwww..",".wwwww....wwwww.",".wwwww....wwwww.","..wwwww..wwwww..","...wwwwwwwwww...","..wwwwwwwwwwww..","..ww..wwww..ww..",".......ww......."],
'check':["................","..............w.","............www.","..w........www..","..ww......www...","...ww....www....","....ww..www.....",".....wwwww......","......www.......",".......w........"],
'plus':["......ww........","......ww........","......ww........","..wwwwwwwwww....","..wwwwwwwwww....","......ww........","......ww........","......ww........"],
'minus':["................","................","................","..wwwwwwwwww....","..wwwwwwwwww...."],
'back':["................",".....w..........","....ww..........","...wwwwwwwwww....","..wwwwwwwwwwww..","...wwwwwwwwww....","....ww..........",".....w.........."],
'reset':["................","....wwwwwww.....","..wwwwwwwwww....",".wwww....wwww...",".www......www...",".www......www...",".wwww....wwww...","..wwww.wwwww....","....www..wwwwww.","..........wwww..","...........ww..."],
}
COL={'w':(248,248,248),'y':(248,208,40),'r':(232,40,40),'g':(40,200,60),'b':(70,170,255),'o':(176,112,48),'k':(40,40,48),'p':(255,150,200)}
def icon(rows):
    im=Image.new('RGBA',(18,18),(0,0,0,0)); px=im.load()
    for y,row in enumerate(rows):
        for x,ch in enumerate(row):
            if ch in COL: px[x+1,y+1]=COL[ch]+(255,)
    out=im.copy(); po=out.load()
    for y in range(18):
        for x in range(18):
            if px[x,y][3]==0:
                for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
                    X,Y=x+dx,y+dy
                    if 0<=X<18 and 0<=Y<18 and px[X,Y][3]>0: po[x,y]=NAVY; break
    return out
sprites=[]  # (name, image)
sprites+= [('round',circle_plate(32,False)),('round_dn',circle_plate(32,True)),
           ('pill',rect_plate(40,20,False,6)),('pill_dn',rect_plate(40,20,True,6)),
           ('small',rect_plate(28,16,False,4)),('small_dn',rect_plate(28,16,True,4)),
           ('stick',stick_base(64)),('knob',circle_plate(24,False))]
for n,r in ICONS.items(): sprites.append(('i_'+n,icon(r)))
tg=Image.open('/mnt/user-data/uploads/2926793.png').convert('RGBA').resize((48,48),Image.NEAREST)
sprites.append(('tg',tg))
panel=Image.new('RGBA',(24,24),(0,0,0,0)); d=ImageDraw.Draw(panel)
d.rectangle([0,0,23,23],fill=NAVY); d.rectangle([1,1,22,22],fill=GD); d.rectangle([2,2,21,21],fill=G); d.line([(2,2),(21,2)],fill=GH); d.line([(2,2),(2,21)],fill=GH)
d.rectangle([4,4,19,19],fill=NAVY); d.rectangle([5,5,18,18],fill=IN)
sprites.append(('panel',panel))
# pack
W=256; x=y=0; rowh=0; rects={}
atlas=Image.new('RGBA',(W,256),(0,0,0,0))
for n,im in sprites:
    if x+im.width>W: x=0; y+=rowh+1; rowh=0
    atlas.paste(im,(x,y)); rects[n]=(x,y,im.width,im.height); x+=im.width+1; rowh=max(rowh,im.height)
H=y+rowh+1; atlas=atlas.crop((0,0,W,H)); atlas.save('assets/z3t_ui.png')
with open('assets/ui_atlas.h','w') as o:
    o.write('// generated by tools/gen_ui.py\n#pragma once\nstruct UiRect{int x,y,w,h;};\nnamespace ui {\n')
    for n,(a,b,c,d_) in rects.items(): o.write('static const UiRect %s={%d,%d,%d,%d};\n'%(n,a,b,c,d_))
    o.write('}\n')
print(atlas.size,len(rects))
bg=Image.new('RGBA',atlas.size,(40,90,40,255)); bg.alpha_composite(atlas); bg.resize((atlas.width*3,atlas.height*3),Image.NEAREST).save('/tmp/ui_preview.png')
