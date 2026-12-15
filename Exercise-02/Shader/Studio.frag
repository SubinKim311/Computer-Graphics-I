#version 120
varying vec3 p,n,local;
uniform int material;
uniform float time;
void main(){
    vec3 V=normalize(-p);
    vec3 N=normalize(n);
    if(material==0) N=normalize(cross(dFdx(p),dFdy(p)));
    if(dot(N,V)<0.0) N=-N;
    vec3 base=vec3(.108,.125,.153);
    float gloss=.025;
    if(material==1){
        gl_FragColor=vec4(vec3(.91,.95,1.0)*(.97+.03*sin(time)),1.);
        return;
    }
    if(material==2){
        float r=length(local.xz);
        float shadow=smoothstep(.55,1.05,length(local.xz/vec2(2.15,4.0)));
        base=vec3(.27,.29,.315)*mix(.16,1.0,shadow);
        if(abs(r-4.28)<.018) base=vec3(.66);
    }
    if(material==3){
        base=vec3(.24,.25,.28);
        gloss=.4;
        if(abs(local.y+.28)<.022){
            gl_FragColor=vec4(.91,.64,.34,1.);
            return;
        }
    }
    if(material==4){
        base=vec3(.69,.105,.055);
        gloss=.68;
        vec3 q=local+vec3(.883411,.91516,.526727);
        float wheel=length(vec2(abs(q.y+.205)-2.445,q.z-.57));
        if(wheel<.58 && abs(q.x)>1.03){
            base=wheel>.405?vec3(.034):vec3(.38,.40,.43);
            gloss=wheel>.405?.05:.62;
        }else if(q.z>1.31 && abs(q.x)<1.17 && q.y>-.95 && q.y<2.1){
            base=vec3(.035,.07,.095);
        }
    }
    vec3 color=base*.29;
    for(int i=0;i<3;i++){
        vec3 d=gl_LightSource[i].position.xyz-p;
        vec3 L=normalize(d);
        float spec=pow(max(0.,dot(N,normalize(L+V))),64.);
        color+=gl_LightSource[i].diffuse.rgb*(base*max(0.,dot(N,L))+gloss*spec)/(1.+.037*dot(d,d));
    }
    if(material==4){
        vec3 R=reflect(-V,N);
        float band=smoothstep(.82,.99,abs(R.x))+.7*smoothstep(.94,.99,R.y);
        color+=gloss*(.65*band+.35*pow(1.-max(0.,dot(N,V)),3.));
    }
    gl_FragColor=vec4(color,1.);
}
