package org.esp32games.adventurer;
final class Challenge {
    static final String[] NAMES={"Rune Vault","Rune Cipher","Clockwork Lock","Guardian Duel","Moonpool Fishing","Relic Forge"};
    static int roll(long seed,int i){int r=(int)seed;for(int j=0;j<=i;j++)r=r*1664525+1013904223;return r>>>8;}
    static int rune(long seed,int i){return roll(seed,i)%4;}
    static int lock(long seed,int i){return roll(seed,i+2)%6;}
    static int fish(long seed,int i){return roll(seed,i+5)%3;}
    static int boss(long seed,int i){return roll(seed,i+10)%3;}
    static int forge(long seed,int i){return 2+roll(seed,i+20)%3;}
    static class Result{int progress,hp,enemy,energy,turn;int[] tumblers=new int[3];boolean valid=true,won;}
    static Result replay(int type,long seed,int attack,int armor,String path){
        Result r=new Result();r.hp=18+armor*2;r.enemy=18+(int)(seed%7);r.energy=type==4?3:2+roll(seed,1)%3;
        if(type==0){Maze m=new Maze(seed);r.valid=m.replay(path)!=null;r.won=m.solved(path);return r;}
        if(type<0||type>=NAMES.length){r.valid=false;return r;}
        for(int i=0;i<path.length();i++){
            if(i>=192||r.won||r.hp<=0){r.valid=false;return r;}
            char c=path.charAt(i);
            switch(type){
                case 1: if(c!='0'+(rune(seed,r.progress)+1+r.progress%2)%4){r.valid=false;return r;}if(++r.progress==6)r.won=true;break;
                case 2: if(c<'A'||c>'C'){r.valid=false;return r;}int k=c-'A';r.tumblers[k]=(r.tumblers[k]+1)%6;r.progress=0;for(int j=0;j<3;j++)if(r.tumblers[j]==lock(seed,j))r.progress++;r.won=r.progress==3;break;
                case 3: int cue=boss(seed,r.progress);if(c=='A'){r.enemy-=cue==2?5+attack:2+attack/2;r.hp-=cue==2?0:4-armor/2;}else if(c=='G'){r.hp-=cue==0?0:cue==1?4:1;r.enemy-=cue==0?2:0;}else if(c=='D'){r.hp-=cue==1?0:cue==0?3:1;r.enemy-=cue==1?2:0;}else{r.valid=false;return r;}r.progress++;r.won=r.enemy<=0&&r.hp>0;break;
                case 4: if(c<'0'||c>'2'){r.valid=false;return r;}r.energy+=fish(seed,r.turn)-1+(c=='0'?2:c=='1'?-2:0);r.turn++;if(r.energy<1||r.energy>6){r.valid=false;return r;}if(c=='0'&&++r.progress==6)r.won=true;break;
                case 5: if(c=='H')r.energy++;else if(c=='C')r.energy--;else if(c=='S'){if(r.energy!=forge(seed,r.progress)){r.valid=false;return r;}r.progress++;r.energy--;if(r.progress==5)r.won=true;}else{r.valid=false;return r;}if(r.energy<0||r.energy>6){r.valid=false;return r;}break;
            }
        }return r;
    }
}
