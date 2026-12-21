package org.esp32games.adventurer;

// Must match firmware maze.h. Java int overflow supplies modulo 2^32.
public final class Maze {
    public final int[] open=new int[25], keys=new int[3];
    private int rng;
    public Maze(long seed){
        rng=(int)seed;
        int[] stack=new int[25]; boolean[] seen=new boolean[25]; seen[0]=true; int depth=1;
        while(depth>0){
            int p=stack[depth-1],count=0;int[] options=new int[4];
            for(int d=0;d<4;d++){int q=neighbor(p,d);if(q>=0&&!seen[q])options[count++]=d;}
            if(count==0){depth--;continue;}
            int d=options[next(count)],q=neighbor(p,d);
            open[p]|=1<<d;open[q]|=1<<((d+2)%4);seen[q]=true;stack[depth++]=q;
        }
        for(int i=0;i<3;i++){int q;boolean used;do{q=1+next(23);used=false;for(int j=0;j<i;j++)if(keys[j]==q)used=true;}while(used);keys[i]=q;}
    }
    private int next(int n){rng=rng*1664525+1013904223;return (rng>>>8)%n;}
    public static int neighbor(int p,int d){
        if(d==0&&p>=5)return p-5;if(d==1&&p%5<4)return p+1;
        if(d==2&&p<20)return p+5;if(d==3&&p%5>0)return p-1;return -1;
    }
    public int[] replay(String path){
        int p=0,mask=0;if(path.length()>192)return null;
        for(int i=0;i<path.length();i++){
            int d="NESW".indexOf(path.charAt(i));
            if(d<0||(open[p]&(1<<d))==0)return null;
            p=neighbor(p,d);if(p<0)return null;
            for(int k=0;k<3;k++)if(keys[k]==p)mask|=1<<k;
        }
        return new int[]{p,mask};
    }
    public boolean solved(String path){int[] a=replay(path);return a!=null&&a[0]==24&&a[1]==7;}
}
