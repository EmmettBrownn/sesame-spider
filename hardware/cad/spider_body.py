"""Parametric source of the custom Sesame spider body (shell, cover, battery hatch, Atom bridge, clamps, eyes, spots, fangs).
Source parametrique du corps araignee de Sesame. Comments are in French. Units: mm.

    pip install numpy scipy trimesh manifold3d shapely networkx
    python spider_body.py [output folder]

The converter cradle and the servo board clamp are provided as STL only.
Robot frame: x towards the back, -y = left side of the robot, z = 0 at the hip servo ears.

Copyright 2026 EmmettBrownn. Licensed under the Apache License, Version 2.0.
"""
import os,sys
import numpy as np,trimesh,manifold3d as mf
from scipy.spatial import ConvexHull
CS,MN=mf.CrossSection,mf.Manifold; MI,RO=mf.JoinType.Miter,mf.JoinType.Round
def tm(q): m=q.to_mesh(); return trimesh.Trimesh(np.array(m.vert_properties)[:,:3],np.array(m.tri_verts),process=True)
def B(x0,x1,y0,y1,z0,z1): return MN.cube([x1-x0,y1-y0,z1-z0]).translate([x0,y0,z0])
def C(x,y,z0,z1,r,n=48): return MN.cylinder(z1-z0,r,r,n).translate([x,y,z0])
def E(cs,z0,z1): return MN.extrude(cs,z1-z0).translate([0,0,z0])
def rect(x0,x1,y0,y1): return CS([[(x0,y0),(x1,y0),(x1,y1),(x0,y1)]])
YC=-2.4
# ---- cotes mesurees sur le vrai robot
Q=dict(prise_l=7.4,prise_e=6.3, ecran_prof=25., atom_dessous=18., inter_prof=25., carte_long=75., usb_l=10.8,usb_e=6.3,usb_long=17.)
# ---- hanches
XA,XR=-2.,53.4; HY=37.4; SERV=[(XA,-1),(XR,-1),(XA,1),(XR,1)]     # x de l'axe, cote (-1 gauche)
# ---- niveaux
ZS=-20.4; ZF=ZS+1.8; ZT0=-2.8; ZT1=-1.2; ZJ=7.; EP=2.2
YG,YD=YC-29.4,YC+29.4; YM0,YM1=-3.7,-2.3                                       # cloison carte / batterie
BX0,BX1=-7.4,58.                                                             # logement batterie
def rr(x0,x1,y0,y1,r): return rect(x0+r,x1-r,y0+r,y1-r).offset(r,RO,2.,64)
def cyl(r,p,q,n=40):
    p,q=np.array(p,float),np.array(q,float); L=np.linalg.norm(q-p); d=(q-p)/L
    return MN.cylinder(L,r,r,n).rotate([0,np.degrees(np.arccos(d[2])),np.degrees(np.arctan2(d[1],d[0]))]).translate(p.tolist())
def SE(c,s,n=2.6,m=None,k=96):
    m=m or n; u=np.linspace(-np.pi/2,np.pi/2,k//2+1); v=np.linspace(0,2*np.pi,k,endpoint=False); p=lambda t,e: np.sign(t)*np.abs(t)**(2/e)
    P_=np.array([[p(np.cos(a),m)*p(np.cos(b),n),p(np.cos(a),m)*p(np.sin(b),n),p(np.sin(a),m)] for a in u for b in v]); return MN.hull_points(P_*np.array(s)+np.array(c))
def yz(p,x0,x1): return E(CS([p]),0,x1-x0).transform([[0,0,1,x0],[1,0,0,0],[0,1,0,0]])   # profil (y,z) tire selon x
def xz(p,y0,y1):
    q=E(CS([p]),0,y1-y0).transform([[1,0,0,0],[0,0,1,y0],[0,1,0,0]]); return q if q.volume()>0 else E(CS([p[::-1]]),0,y1-y0).transform([[1,0,0,0],[0,0,1,y0],[0,1,0,0]])
B9=lambda z0,z1: B(-199,199,-99,99,z0,z1)
def formes(e=0.):
    tete=SE((-9,YC,12),(21.6-e,25-e,22-e),3.4,3.6); abdo=SE((45.5,YC,11),(42.5-e,27.4-e,26.4-e),2.4,3.2); tail=SE((25.7,YC,0),(41.5-e,30.8-e,12.4-e),9.,6.)
    return tete,abdo,tail
def dessous(e=0.):       # bas de la coque : pentes a 45 degres maximum, donc sans support
    t,a,w=formes(e); z0=ZS+(1.8 if e else 0); top=ZJ+(.01 if e else 0)
    av=MN.hull(E(rr(-14+e,20,YC-14+e,YC+14-e,4),z0,z0+.5)+(t^B9(0,top)))
    ar=MN.hull(E(rr(30,67-e,YC-13+e,YC+13-e,4),z0,z0+.5)+(a^B9(1,top)))
    y=30.8 if not e else 29.4; x0,x1=(-16.6,68.) if not e else (-15.,66.4)
    rc=1. if e else 4.; ce=MN.hull(E(rr(x0+3*(e==0),x1-3*(e==0),YC-y+3*(e==0),YC+y-3*(e==0),rc),z0,z0+.1)+E(rr(x0,x1,YC-y,YC+y,rc),z0+(3 if not e else .1),2.))
    return av+ar+ce+(w^B9(0,top))
DX=86.5                                                                      # face arriere (interrupteur)
SL,SH,SZ0=19.2,13.0,3.2                                                      # fente de l'interrupteur
def bloc_arr(e=0.):
    w=13.6-e; return MN.hull(E(rr(58,DX-e,YC-w,YC+w,3),0+(.0 if not e else .8),ZJ+.1)+E(rr(58,DX-17,YC-w,YC+w,3),ZS+1.8*(e>0)+2,ZS+1.8*(e>0)+2.5))
def poches():
    p=MN(); v=MN(); trous=MN()
    for ax,s in SERV:
        d=1 if ax==XR else -1                                                # l'axe est du cote du bout exterieur
        X=lambda u0,u1:sorted((ax-d*u0,ax-d*u1)); Y=lambda a,b:sorted((YC+s*(HY+a),YC+s*(HY+b)))   # u vers l'autre servo ; a > 0 vers l'exterieur
        bx=lambda u0,u1,a,b,z0,z1:B(*X(u0,u1),*Y(a,b),z0,z1)
        ch=lambda u0,u1,z0,z1:E(CS.hull_points([(ax-d*u0,YC+s*(HY-10)),(ax-d*u0,YC+s*(HY+4.6)),(ax-d*(u0+(3.4 if u0<0 else 2.5)),YC+s*(HY+8.6)),(ax-d*(u1-2.5),YC+s*(HY+8.6)),(ax-d*u1,YC+s*(HY+6)),(ax-d*u1,YC+s*(HY-10))]),z0,z1)
        for u0,u1 in ((-14.6,-6.1),(16.6,22.7)): p+=MN.hull(ch(u0,u1,ZS+2,0)+ch(u0,u1,ZS+2,-1)^B9(ZS,0)); p+=MN.hull(ch(u0,u1,ZS+2,ZS+2.1)+E(ch(u0,u1,0,1).slice(.5).offset(-1.6,MI),ZS,ZS+.1))
        v+=bx(-6.1,16.6,-6.15,20,ZS-1,9)                                     # servo
        # passage du cable derriere le servo : ouvert vers l'interieur de la coque, plafond en pente
        w0,w1=-13.0,-6.0
        pf=[(ax-d*w0,ZF+0),(ax-d*w1,ZF+0),(ax-d*w1,-9.3),(ax-d*(w1-1.4),-9.3),(ax-d*w0,-14.6)]; y0,y1=Y(6.2,-9.2); v+=xz(pf,y0,y1)
        y0,y1=Y(-2.6,-9.2); v+=B(*X(w0,w1),y0,y1,ZF,-1.)                      # vers l'interieur : grande fenetre
        for u in (-8.73,19.07): trous+=C(ax-d*u,YC+s*HY,-7.5,1,.87,24)+MN.cylinder(1.,1.0,1.45,24).translate([ax-d*u,YC+s*HY,-.95])
    return p,v,trous
dCA=(0,-10.6,-13.5); HXc,ycc=44.6,-6.8                                         # carte servos : decalage par rapport a l'ancien robot
dCV=(12.5,-6.,ZT1)                                                         # convertisseur
VIS_B=[(71.5,YC+16.5),(71.5,YC-16.5),(-17.,YC+19.),(-17.,YC-19.)]      # vis du couvercle, par-dessous
BRO=7.62                                                                        # broches de l'Atom : distance a son axe (2 rangees a 15,24 mm)
PONT=[(40.5,14.6),(61.,14.6)]; ZA=18.2; AX0=38.                              # Atom : poteaux, dessous, avant
XG,ZE=-26.9,15.2; ZC=ZE-1.85                                                  # ecran : plan de la vitre, centre de la fenetre
# ---- trappe : contour du premier essai (jeu 0,3 valide en vrai) + une patte arriere tenue par 1 vis M2x6 noyee
LX,LY=61.6,6.; LR=ZS+3.; LT=LR+1.1                                             # vis, dessus de la patte, dessus de sa nervure
def creux_patte():     # logement de la patte : plafond en pente a 45 degres puis plat de 4,8 mm seulement
    h=3.6; z0=LR+.2; q=[(LY-h,ZS-1),(LY+h,ZS-1),(LY+h,z0),(LY+h-1.2,z0+1.2),(LY-h+1.2,z0+1.2),(LY-h,z0)]
    return yz_(q,BX1-.1,65.3)
def yz_(q,x0,x1): return E(CS([np.array(q).tolist()]),0,x1-x0).transform([[0,0,1,x0],[1,0,0,0],[0,1,0,0]])
def grille():          # support integre du plafond de la batterie : 3 blocs separes (chacun se decolle seul), cases de 7 mm, 2 traits partout (Bambu Studio decoupe en mode classique)
    z1=ZT0-.2; o=MN()
    for a,b,X in((BX0+.9,14.1,(-4.4,3.2,10.8)),(15.1,36.9,(18.4,26.,33.6)),(37.9,BX1-.9,(41.2,53.6))):
        for e,z0,z in((.42,ZS,z1),):
            o+=sum([B(a,b,y-e,y+e,z0,z) for y in(4.8,12.35,19.9)],MN())+sum([B(x-e,x+e,YM1+.9,YD-.9,z0,z) for x in X],MN())
            if b>47: o+=B(47.7-e,47.7+e,2.6,22.1,z0,z)
    return o
def corbeau(c,z,n=4):  # remplace une marche dans le vide a la cote z par une pente a 45 degres dessous
    h,b=c.slice(z+.1),c.slice(z-.1); m=h-b
    return c+sum([E(m^b.offset(.2*(n-k)+.02,mf.JoinType.Miter),z-.2*(k+1),z-.2*k+.01) for k in range(n)],MN())
PAG=(59.2,-4.9)                                                                 # poteau arriere gauche de l'Atom, a l'ecart du fil GND
def stops():   # butees de batterie, dessous en pente : pas de porte a faux
    return MN.hull(B(47.,48.4,YM1,YM1+4,ZS+7,ZT0)+B(47.,48.4,YM1,YM1+.1,ZS+3,ZT0))+MN.hull(B(47.,48.4,YD-4,YD,ZS+7,ZT0)+B(47.,48.4,YD-.1,YD,ZS+3,ZT0))
def conge():   # pied des parois : au moins 1,7 mm de matiere entre le fond et les cotes (sinon le chanfrein exterieur amincit la jonction a 0,2 mm)
    o=MN(); e=dessous(0)+(bloc_arr(0)^B9(-99,ZJ))
    for i in range(16):
        z=ZF-.2+.2*i; s=e.slice(z+.02); o+=E(s-s.offset(-1.7,MI),z,z+.201)
    return o
def coque():
    joues=E(rr(DX-14,DX,YC-13.6,YC+13.6,3),ZJ-.1,SZ0+SH)
    joues-=xz([(0,ZJ-1),(DX-4.5,ZJ-1),(DX-4.5,ZJ),(DX-4.5-9.5,ZJ+9.5),(0,ZJ+9.5)],-99,99)   # bord avant des joues a 45 degres : pas de support
    ext=dessous(0)+(bloc_arr(0)^B9(-99,ZJ))+joues
    inn=dessous(EP)+bloc_arr(EP)+E(rr(58,DX-2.05,YC-11.6,YC+11.6,2),1,40)
    p,v,tr=poches()
    c=(ext+p)-(inn^B9(ZF,99))
    c-=v
    env=dessous(.0)+bloc_arr(0)
    f=MN()
    # logement de la batterie : cloison, bouts, plancher haut
    f+=B(BX0-1.6,BX1+1.6,YM0,YM1,ZS,ZT1)+B(BX0-1.6,BX0,YM0,YD+.8,ZS,ZT1)+B(BX1,BX1+1.6,YM0,YD+.8,ZS,ZT1)+B(BX0-1.6,BX1+1.6,YM0,YD+.8,ZT0,ZT1)
    # carte servos : deux rails et deux picots
    cx0,cx1,cy0,cy1=[a+b for a,b in zip((1.6,56.6,-18.8,5.2),(dCA[0],dCA[0],dCA[1],dCA[1]))]; zb=1+dCA[2]
    f+=B(cx0+12,cx1-1,cy0+.6,cy0+2.4,ZF-.1,zb)+B(cx0+12,cx1-1,cy1-2.4,cy1-.6,ZF-.1,zb)
    for x in (cx0+1.5,cx0+12,cx1-14.5): f+=B(x,x+1.8,cy0+.6,cy1-.6,ZF-.1,zb)
    hx=HXc+dCA[0]; hy=ycc+dCA[1]
    f+=C(hx,hy+8,ZF-.1,zb+7.4,2.0)+C(hx,hy-8,ZF-.1,zb+4,2.0)+C(hx,hy+8,ZF-.1,zb,3.4)+C(hx,hy-8,ZF-.1,zb,3.4)
    # butees de batterie, poteaux de l'Atom, plots du convertisseur
    f+=stops()
    for x,y in PONT: f+=C(x,y,ZT1-.1,ZA-1.8,3.0)+MN.cylinder(8,4.0,3.0,48).translate([x,y,ZT1])
    f+=MN.hull(C(61.,14.6,ZT1-.1,ZT1+.1,4.)+B(58.,59.6,11.,16.6,ZT1-6.5,ZT1))         # poteau arriere droit : appui en pente sur le mur
    f+=C(*PAG,ZF-.1,ZA-1.8,2.0)+MN.hull(C(*PAG,ZF-.1,2.,2.0)+B(58.,59.6,-3.8,-2.5,ZF-.1,-1.4))+C(36.6,-2.9,ZT1-.1,ZA-1.8,1.7)
    for x,y in PLOTS: f+=C(x,y,ZT1-.1,ZT1+3,2.8)
    # rails de l'ecran
    for s in(-1,1):
        y=lambda a,b:sorted((YC-.25+s*a,YC-.25+s*b))
        f+=B(XG+1.3,XG+4.6,*y(13.95,15.5),ZS,22)+B(XG+2.95,XG+4.6,*y(12.8,15.5),ZS,22)
    f+=B(XG-.2,XG+4.6,YC-15,YC+15,ZS,ZC-13.9-.15)
    f+=B(59.,67.6,LY-6.,23.,ZF-.1,LT+1.8)+C(LX,LY,LR,-11.2,3.3)                   # socle de la vis de trappe
    f=f^(env+E(rr(-15,66.4,YG-.5,YD+.5,4),ZS,99)+E(rr(DX-14,DX,YC-13,YC+13,3),0,99)+(formes(EP+.35)[0]^B9(ZJ-.1,99)))
    c+=f+(conge()-v)+(B(BX0-1.6,BX1+1.6,YD,YC+30.8,ZS,ZS+3.1)-v)   # le mur droit de la batterie descend jusqu'a la table
    c-=B(BX0,BX1,YM1,YD,ZS-1,ZT0)-stops()        # la batterie entre par-dessous
    c-=v-B(-15.1+0,66.5,YG+.0,YD-0,ZS,99)                                       # rien ne depasse dans les poches
    # levre interieure qui centre le couvercle
    t1=dessous(EP-1.05).slice(ZJ-.05)-dessous(EP).slice(ZJ-.05); lev=E(t1,ZJ-.2,ZJ+2.)
    c+=lev-B(DX-16,199,-99,99,0,99)-B(-99,XG+1,YC-15.5,YC+15.5,0,99)
    for x,y in VIS_B:                                                             # 4 vis du couvercle, par-dessous
        k=1 if x>0 else -1; f2=C(x,y,-20,ZJ,3.6)+MN.hull(C(x,y,ZJ-6,ZJ,3.6)+C(x+k*5,y+np.sign(y-YC)*3,ZJ-13,ZJ-12.9,1.5)); c+=(f2^MN.hull(dessous(0)))^dessous(.3); c-=C(x,y,-40,ZJ-2.6,2.5)+C(x,y,0,ZJ+3,1.2,24)+C(x,y,ZJ,ZJ+5,3.6)
    c-=xz([(87.3-23.4,-23.4),(120,-23.4),(120,-10),(77.3,-10)],-99,99)     # arriere du dessous : pente nette a 45 degres, sans petite marche dans le vide
    # trous
    c-=tr
    for x,y in PONT: c-=C(x,y,ZA-1.8-6,ZA+3,.87,24)
    for x,y in PLOTS: c-=C(x,y,ZT1-1.15,ZT1+5,.87,24)
    c-=C(hx,hy+8,zb+.6,zb+9,.87,24)
    c-=E(rr(48.6,57.6,14.5+2.9,14.5+12,2),ZT0-1,ZT1+1)                              # la prise du robot descend vers la batterie
    c-=B(BX0-3,BX0+1,4,9,-18.7,-16.3)+B(BX0-3,BX0+1,16,21,-18.7,-16.3)+creux_patte()+C(LX,LY,LR,-12.1,.87,24)+B(BX1-.1,BX1+2.6,15.,22.,ZS-1,LR)   # trappe : 2 crans devant, patte vissee et creux pour l'ongle derriere
    k=lambda e,z:E(rr(BX0-e,BX1+e,YM1-e,YD+e,.05),z,z+.01); c-=MN.hull(k(.5,ZS-.01)+k(0,ZS+.5))+MN.hull(yz_([(LY-4.1,0),(LY+4.1,0),(LY+4.1,.01),(LY-4.1,.01)],BX1,65.8).translate([0,0,ZS-.01])+yz_([(LY-3.6,0),(LY+3.6,0),(LY+3.6,.01),(LY-3.6,.01)],BX1,65.3).translate([0,0,ZS+.49]))   # bord du dessous adouci : le pied d'elephant ne serre pas la trappe
    for s,z in ((-1,4.),(1,4.)): c-=croc_logement(s)
    # encoches des cables de pieds, ouvertes en haut, bords adoucis
    for s in(-1,1):
        y0,y1=sorted((YC+s*26,YC+s*33)); c-=xz([(23.,ZJ+9),(23.,2.),(24.2,.8),(27.2,.8),(28.4,2.),(28.4,ZJ+9)],y0,y1)
    # fente de l'interrupteur, ouverte en haut
    c-=B(DX-9,DX+9,YC-SL/2,YC+SL/2,SZ0,60)
    c-=B(DX,DX+9,YC-15,YC+15,-.5,60)
    c-=B(DX-14,DX-2.05,YC-11.6,YC+11.6,1.0,60)
    return corbeau(c,2.)
PLOTS=[(9.8,13.6),(31.8,13.6)]
def fen(x0,x1,y0,y1,z0,z1,ev=0.):   # fenetre de l'ecran : bas arrondi, coins du haut a 45 degres (pas de bavure a l'impression)
    def f(x,d):
        q=[(y0-d,z1+d-1.5),(y0-d+1.5,z1+d),(y1+d-1.5,z1+d),(y1+d,z1+d-1.5)]+[(cy+(2.2+d)*np.cos(t),z0+2.2+(2.2+d)*np.sin(t)) for cy,a in((y1-2.2,-np.pi/2),(y0+2.2,-np.pi)) for t in np.linspace(a,a+np.pi/2,24)]
        return E(CS.hull_points(np.array(q).tolist()),0,.01).transform([[0,0,1,x],[1,0,0,0],[0,1,0,0]])
    return MN.hull(f(x0,ev)+f(x1,0))
def rbx(x0,x1,y0,y1,z0,z1,r,ev=0.):   # percage arrondi selon x, evase de ev vers l'avant (x0)
    f=lambda x,d:E(rr(y0-d,y1+d,z0-d,z1+d,r+d),0,.01).transform([[0,0,1,x],[1,0,0,0],[0,1,0,0]])
    return MN.hull(f(x0,ev)+f(x1,0))
def normale(prim,p):   # point et normale de la surface convexe la plus proche dans la direction (depuis son centre)
    v=np.array(prim.to_mesh().vert_properties)[:,:3]; e=ConvexHull(v).equations; o=v.mean(0); d=np.array(p,float)-o; d/=np.linalg.norm(d); den=e[:,:3]@d; t=np.where(den>1e-9,-(e[:,:3]@o+e[:,3])/np.where(den>1e-9,den,1),1e9); q=o+d*t.min()
    w=np.exp(-((e[:,:3]@q+e[:,3])**2)/.02); n=(e[:,:3]*w[:,None]).sum(0); return q,n/np.linalg.norm(n)
OEIL=((18.2,20.5,4.1),(7.0,28.2,3.3)); TACHES=((31,17.0,3.6),(42,21.,4.4),(55.5,21.,4.4),(67.5,17.5,3.4)); PR=1.0       # ecart a l'axe, hauteur ou position, rayon
def decors():
    t,a,_=formes(0); L=[]
    for s in(-1,1):
        for i,(y,z,r) in enumerate(OEIL):
            e=ConvexHull(np.array(t.to_mesh().vert_properties)[:,:3]).equations; ok=e[:,0]<-1e-6; x=(-(e[ok,1]*(YC+s*y)+e[ok,2]*z+e[ok,3])/e[ok,0]).max(); L.append(('oeil%d'%i,normale(t,(x,YC+s*y,z)),r,r*.8))
        for i,(x,y,r) in enumerate(TACHES):
            e=ConvexHull(np.array(a.to_mesh().vert_properties)[:,:3]).equations; ok=e[:,2]>1e-6; z=(-(e[ok,0]*x+e[ok,1]*(YC+s*y)+e[ok,3])/e[ok,2]).min(); L.append(('tache%d'%i,normale(a,(x,YC+s*y,z)),r,.75))
    return L
def poser(m,q,n):       # l'axe z local suit la normale
    n=np.array(n); u=np.cross([0,0,1.],n) if abs(n[2])<.99 else np.array([1.,0,0]); u/=np.linalg.norm(u); v=np.cross(n,u); return m.transform(np.c_[u,v,n,q].tolist())
def bouton(r,h):         # base plate dans son logement, dessus bombe
    R_=(r*r+h*h)/(2*h); return MN.cylinder(PR,r,r,64)+(MN.sphere(R_,128).translate([0,0,h-R_+PR])^C(0,0,PR-.01,PR+h+1,r,64))
CR=(5.6,2.9)                                                                   # crocs : ecart a l'axe, rayon
def croc(s):
    y=YC+s*CR[0]; xb=-29.3     # dos plat vertical
    d=lambda rx,ry,z,yy:MN.sphere(1,40).scale([rx,ry,ry]).translate([xb,yy,z])
    return MN.hull(d(3.3,CR[1],3.4,y)+d(2.4,1.3,-5.2,y-s*1.0))^B(-99,xb,-99,99,-99,99)
def croc_logement(s):      # empreinte du contour du croc, fond plat
    xb=-29.3; q=croc(s).transform([[0,1,0,0],[0,0,1,0],[1,0,0,0]]).project().offset(.2,RO,2.,48)   # contour dans le plan (y,z)
    return E(q,xb-20,xb).transform([[0,0,1,0],[1,0,0,0],[0,1,0,0]])
def couvercle():
    t,a,w=formes(0); ti,ai,wi=formes(EP); hx=B9(ZJ,99)
    ZL=SZ0+SH+.15
    arr=MN.hull(E(rr(DX-15,DX,YC-13.6,YC+13.6,3),ZL,ZL+.6)+(a^B(50,DX-.5,YC-13.6,YC+13.6,24.5,29.)))
    k7=(1-(ZJ/12.4)**6)**(1/6); w2=SE((25.7,YC,ZJ),(41.5*k7,30.8*k7,5.4),9.,6.)      # epaule du couvercle : part du bord de la coque et reste droite jusqu'au-dessus de la levre (sinon le bord ne tient qu'a 0 mm)
    ext=((t+a+w+w2)^hx)+arr
    inn=ti+ai+wi+(E(rr(DX-20,DX-2.05,YC-11.4,YC+11.4,2),0,20.))
    c=ext-inn
    c-=E(rr(DX-14.3,DX+20,YC-13.9,YC+13.9,3),0,ZL)           # la face arriere de la coque
    c-=B(DX,DX+9,YC-15,YC+15,0,17.6)                                              # collerette de l'interrupteur
    # Atom : levre au-dessus, cadre autour
    x0,x1,y0,y1=AX0,AX0+23.9,YC-12.05,YC+12.05; zt=ZA+16.9
    cadre=E(rr(x0-2,x1+2,y0-2,y1+2,2),zt-5,40)^MN.hull(a); cadre-=E(rr(x0-.45,x1+.45,y0-.45,y1+.45,1.),0,zt+.15)
    c-=B(x0-.45,x1+.45,y0-.45,y1+.45,20,zt+.15); c+=cadre
    f=lambda z,d:E(rr(x0+1.4-d,x1-1.4+d,y0+1.4-d,y1-1.4+d,2+d),z,z+.02); c-=MN.hull(f(zt-1,0)+f(zt+.9,0))+MN.hull(f(zt+.9,0)+f(zt+4,2.4))
    for sgn in(-1,1):                                                              # 8 nervures du cadre valide en vrai (essai 1b) : l'Atom fait 23,5 a la face, elles tiennent le haut
        for u in(-7.5,7.5):
            for axe,w0,mid in(('x',x1-x0,(x0+x1)/2),('y',y1-y0,YC)):
                dm=lambda h:min(23.5+(w0-23.5)*(h-2)/9.7,w0)/2+.15; e_=w0/2+.65
                q=[(mid+sgn*a_,z_) for a_,z_ in((e_,zt+.2),(dm(0),zt+.2),(dm(3.8),zt-3.8),(w0/2+.45,zt-4.6),(e_,zt-4.6))]
                um=YC+u if axe=='x' else (x0+x1)/2+u; q=q if CS([q]).area()>0 else q[::-1]
                c+=xz(q,um-.6,um+.6) if axe=='x' else yz_(q,um-.6,um+.6)
    zu=ZA+7.98; ul,ue=Q['usb_l']+1.6,Q['usb_e']+1.6
    us=rbx(70,95,YC-ul/2,YC+ul/2,zu-ue/2,zu+ue/2,2.4)+rbx(x1-1,75,YC-ul/2,YC+ul/2,zu-ue/2,zu+ue/2,2.4); c-=us
    c-=cyl(1.3,(AX0+23.9-15.95,-40,ZA+8.2),(AX0+23.9-15.95,YC-10,ZA+8.2),32)       # acces au petit bouton de l'Atom
    # fenetre de l'ecran et appui plat derriere
    yc=YC-.25; c-=B(XG-.3,XG+6,yc-13.8,yc+13.8,0,ZC+9.95)+B(XG+1.15,XG+6,yc-15.8,yc+15.8,0,ZC+14.3)
    c-=fen(-40,XG+.1,yc-11.5,yc+11.5,ZE-6.4,ZE+6.4)+fen(-31.5,XG-.9,yc-11.5,yc+11.5,ZE-6.4,ZE+6.4,2.6)
    c+=(B(XG+.05,XG+2.9,yc-4.2,yc+4.2,ZC+14.1,ZC+17)+B(XG+.05,XG+2.9,yc+7.,yc+13,ZC+14.1,ZC+19)+B(XG+.05,XG+2.9,yc-13,yc-7,ZC+14.1,ZC+19))^t     # butee : l'ecran ne remonte pas
    # vis du couvercle : 4 plots, vis par-dessous
    for x,y in VIS_B:
        k=1 if x>0 else -1; q=np.sign(y-YC); c+=MN.hull(C(x,y,ZJ+.05,ZJ+6,3.2)+C(x+k*4,y+q*4,ZJ+9,ZJ+13,3.2))^(a+t); c-=C(x,y,ZJ-1,ZJ+5,.87,24)
    # joint : place pour la levre de la coque
    s1=dessous(EP-1.05-.25).slice(ZJ-.05); jeu=E(s1,ZJ-1,ZJ+2.3)
    for x,y in VIS_B: jeu-=C(x,y,0,40,3.2)
    jeu-=B(-99,XG+.7,YC-15.2,YC+15.2,0,40)      # pas de levre devant : le bord de la fenetre reste net
    c-=jeu
    for n,(q,nn),r,h in decors(): c-=poser(C(0,0,-PR,6,r+.2,64),q,nn)
    return max(c.decompose(),key=lambda q:q.volume())
def decor_pieces():
    return [(n,poser(bouton(r,h).translate([0,0,-PR]),q,nn),bouton(r,h)) for n,(q,nn),r,h in decors()]
def trappe(h1=LR,h2=LT):          # contour et 2 crans du premier essai. Talons en rampe, fins et bas : ils passent devant la batterie calee contre ses 2 butees et la repoussent en glissant ; creux de 0,4 mm sous elle
    g=.3; x0,x1,y0,y1=BX0+g,BX1-g,YM1+g,YD-g; z1=ZF; zt=-17.
    p=MN.hull(E(rr(x0+.4,x1-.4,y0+.4,y1-.4,.8),ZS,ZS+.01)+E(rr(x0,x1,y0,y1,1.),ZS+.4,z1))
    p-=E(rr(x0+1.4,47.6,y0+2.6,y1-2.6,1.),z1-.4,z1+1)
    for a,b in((4.3,8.7),(16.3,20.7)): p+=xz([(x0,z1-.5),(x0+1.4,z1-.5),(x0+1.4,z1+.1),(x0+.35,zt),(x0,zt)],a,b)+B(x0-1.6,x0+.1,a,b,-18.4,zt)
    p+=MN.hull(E(rr(x1-8,64.5,LY-2.8,LY+2.8,1.6),ZS,ZS+.01)+E(rr(x1-8,64.9,LY-3.2,LY+3.2,2.),ZS+.4,h1))+E(rr(x1-6,64.9,LY-2.,LY+2.,1.),h1-.1,h2)     # patte
    # variante de secours : trappe(ZS+2.8,ZS+3.6), 0,5 mm de plus sous le plafond affaisse du creux
    p-=C(LX,LY,ZS-1,ZS+1.7,2.2)+MN.cylinder(.95,2.2,1.25,64).translate([LX,LY,ZS+1.7-.001])+C(LX,LY,ZS,9,1.25,32)      # tete de vis noyee, fond en cone : rien dans le vide
    return p
def pont():
    x0,x1,y0,y1=AX0,AX0+23.9,YC-12.05,YC+12.05; z0=ZA-1.8
    p=E(rr(x0-1.8,x1+1.4,y0-1.8,y1+1.8,2),z0,ZA+6)-E(rr(x0-.25,x1+.25,y0-.25,y1+.25,1.2),ZA,99)
    p-=B(x1-1,x1+9,YC-8.5,YC+8.5,ZA,99)                                             # prises Grove et USB
    for x,y in PONT: p+=MN.hull(C(x,y,z0,ZA,3.1)+B(x-3.4,x+3.4,8,9,z0,ZA))
    p+=E(rr(33.8,40,-6,.2,2),z0,ZA)
    p-=E(rr(43.4,56.6,YC-10.2,YC+10.2,1.),0,ZA+.01)+E(rr(50.,60.8,YC-10.2,YC-5.1,1.),0,ZA+.01)          # une seule grande ouverture : les 4 broches et de la marge autour
    for x,y in PONT: p-=C(x,y,0,40,1.15,24)
    return p

# ======== Trappe de batterie (version finale) ========
F=-32.; G_=.35; MU=1.4; SOL=1.; YL=YC-27.5         # profondeur, dessous, jeu sous le ventre, parois, fond, bord gauche
X0,X1,Y0,Y1=BX0+.3,BX1-.3,YM1+.3,YD-.3; ZR=ZF                # contour dans l'ouverture (jeu 0,3 valide), dessus du rebord
ZP=-18.8                    # appui de la batterie
H1,H2=ZS+2.8,ZS+3.6                                          # patte : nervure basse
XBQ=30.                                                     # fin de la banquette de droite
def trappe_batterie():
    f=lambda d,z,y0=YL:E(rr(X0+d,X1-d,y0+d,Y1-d,3.),z,z+.01)
    o=MN.hull(f(3.8,F)+f(0,F+3.8)+f(0,ZS-G_-.01))
    o+=E(rr(X0,X1,Y0-9,Y1,3.),ZS-G_-.1,ZR)^B(-99,99,Y0,99,-99,99)
    o+=MN.hull(B(X1-6,X1,LY-5,LY+5,F,ZS-G_)+B(X1,64.9,LY-4,LY+4,ZS-G_-.6,ZS-G_))   # sous la patte : pente a 45 degres
    i=MN.hull(f(MU+3.8,F+SOL)+f(MU,F+SOL+3.8)+f(MU,ZR+9)); 
    i-=B(X1-2.4,X1+9,LY-5,LY+5,-99,99)                                             # pied de patte plein
    p=o-i
    # appuis de la batterie, sans plot au milieu (un fil pourrait se coincer dessus) : tablette devant, banquette a droite, faces en pente vers le creux
    r=7.55; yb=YM1+28.85-r; t0=.34; arc=[(yb+r*np.sin(t),ZP+r-r*np.cos(t)) for t in np.linspace(t0,.85,10)]     # dessous arrondi de la batterie, bord droit seulement
    app=yz_([(arc[0][0]-3.,F+.5),(Y1-.2,F+.5),(Y1-.2,arc[-1][1])]+arc[::-1],X0+.2,XBQ)
    app+=xz([(X0+.2,F+.5),(1.6,F+.5),(-1.6,ZP),(X0+.2,ZP)],Y0-1,Y1-.2)
    p+=app^(MN.hull(o^B(-99,99,-99,99,F,ZS-G_))+B(X0,X1,Y0,Y1,ZS-G_-.1,99))-B(-99,X0+1.4,-99,99,ZR,99)
    x0=X0; z1=ZR; zt=-17.
    # 2 crans bas : la batterie peut etre calee contre le mur avant, son bout arrondi passe au-dessus
    for a,b in((4.2,8.8),(16.2,20.8)): p+=xz([(-8.4,-18.5),(x0,-18.5),(x0,z1-.6),(-5.8,z1-.6),(-6.2,z1),(-6.6,-18.1),(-7.35,-18.1),(-7.5,-17.95),(-7.6,-17.5),(-8.15,-17.5),(-8.4,-17.75)],a,b)
    p+=E(rr(X1-2.3,64.9,LY-3.2,LY+3.2,1.6),ZS-G_-.1,H1)+E(rr(X1-2.3,64.9,LY-2.,LY+2.,1.),H1-.1,H2)
    s=ZS+.9; p-=C(LX,LY,F-1,s+.001,2.6)+MN.cylinder(1.3,2.6,1.3,64).translate([LX,LY,s])+C(LX,LY,F,9,1.3,32)                            # vis : cone au fond, il guide la pointe
    return p

# ======== Brides du couvercle ========
XM_=(XA+XR)/2; ZO=2.5; JEU=.6           # milieu entre les 2 servos, dessus des oreilles, serrage : pied a 0,4 mm des oreilles quand le doigt touche
L=10.75; YI=31.15; E_=3.; ZL2=9.6        # demi-longueur, face interieure, epaisseur du montant, depart de la pente a 45 degres
def bride(zl=None):                    # repere local : x autour du milieu, y depuis l'axe du robot, cote droit
    z0=ZO+JEU; zl=ZL2 if zl is None else zl; r=2.6
    p=yz_([(YI,z0),(42.4,z0),(43.,z0+.6),(43.,z0+2.6),(42.4,z0+3.2),(YI+E_+1.,z0+3.2),(YI+E_,z0+4.2),(YI+E_,zl+2.6),(YI+E_-1.2,zl+3.8),(YI-r,zl+r+1.),(YI-r-.6,zl+r+.8),(YI-r-.6,zl+r+.6),(YI,zl)],-L,L)
    p-=xz([(-3.4,-9),(3.4,-9),(3.4,z0+3.),(1.2,z0+5.2),(-1.2,z0+5.2),(-3.4,z0+3.)],0,99)      # passage des cables des pieds
    for s in(-1,1):
        x=s*8.63; p-=C(x,37.4,0,9,1.2,32)+C(x,37.4,z0+1.2,z0+9,2.2,40)+B(min(x,x+s*9),max(x,x+s*9),35.2,39.6,z0+1.2,z0+9)
    return p

# ======== Export : chaque piece posee a plat, dans son sens d'impression ========
def pose(m): b=m.bounding_box(); return m.translate([-b[0],-b[1],-b[2]])
def pieces():
    D=sorted(decor_pieces(),key=lambda t:-t[2].bounding_box()[3]); yt=MN()
    for i,(n,_,m) in enumerate(D): yt+=m.translate([i%4*14.,i//4*14.,-m.bounding_box()[2]])
    q=pose(bride())
    return {'body-shell_black':coque()+grille(),'cover_white':couvercle(),'atom-bridge_black':pont(),'battery-hatch_white':trappe_batterie(),
            'cover-clamps-x2_white':q+q.translate([q.bounding_box()[3]+8,0,0]),'eyes-and-spots_black':yt,
            'fangs_white':pose(croc(-1).rotate([0,90,0]))+pose(croc(1).rotate([0,90,0])).translate([0,10,0])}
if __name__=='__main__':
    out=sys.argv[1] if len(sys.argv)>1 else 'out'; os.makedirs(out,exist_ok=True)
    for n,m in pieces().items():
        t=tm(pose(m)); t.export(os.path.join(out,n+'.stl')); print(n,'watertight',t.is_watertight,'%.2f cm3'%(t.volume/1000),t.extents.round(1).tolist())
