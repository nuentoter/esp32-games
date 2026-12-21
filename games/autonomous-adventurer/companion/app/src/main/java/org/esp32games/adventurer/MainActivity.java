package org.esp32games.adventurer;

import android.Manifest;
import android.app.*;
import android.bluetooth.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.graphics.*;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.*;
import org.json.*;

public class MainActivity extends Activity {
    static final int BG=0xff151b20,PANEL=0xff293d3a,INK=0xfff0e6cf,GOLD=0xffdfbb79,MUTED=0xffaab8b3;
    static final UUID SPP=UUID.fromString("00001101-0000-1000-8000-00805f9b34fb");
    final Handler handler=new Handler(Looper.getMainLooper());
    final ExecutorService writer=Executors.newSingleThreadExecutor();
    volatile BluetoothSocket socket; volatile boolean connected; volatile int session;
    SharedPreferences local; JSONObject state=new JSONObject();
    String address="",path="",questKey="",notice="Pair your ESP32 in Bluetooth settings.";
    LinearLayout root,body; TextView status; Button connect,disconnect;
    int page=0; Maze maze;
    int kind(){return Math.max(0,Math.min(5,state.optInt("kind",0)));}
    long mazeSeed(){return state.optLong("mazeSeed",0);}
    Challenge.Result result(){return Challenge.replay(kind(),mazeSeed(),state.optInt("attack"),state.optInt("defense"),path);}
    final Runnable poll=new Runnable(){public void run(){if(connected)send("GET");handler.postDelayed(this,4000);}};
    @Override public void onCreate(Bundle b){
        super.onCreate(b);local=getSharedPreferences("adventure",MODE_PRIVATE);
        address=local.getString("address","");
        try{state=new JSONObject(local.getString("snapshot","{}"));}catch(JSONException ignored){}
        restoreMaze();
        root=new LinearLayout(this);root.setOrientation(1);root.setBackgroundColor(BG);
        root.setPadding(dp(16),dp(12),dp(16),dp(10));
        if(Build.VERSION.SDK_INT>=35)root.setOnApplyWindowInsetsListener((v,i)->{android.graphics.Insets in=i.getInsets(WindowInsets.Type.systemBars());v.setPadding(dp(16)+in.left,dp(12)+in.top,dp(16)+in.right,dp(10)+in.bottom);return i;});
        setContentView(root);
        TextView title=text("Pocket Adventurer",25,GOLD);title.setTypeface(android.graphics.Typeface.SERIF,android.graphics.Typeface.BOLD);root.addView(title);
        status=text("",13,MUTED);root.addView(status);
        LinearLayout controls=row(root);
        connect=button(controls,"Connect",v->pickDevice());
        button(controls,"Pair",v->startActivity(new Intent(Settings.ACTION_BLUETOOTH_SETTINGS)));
        disconnect=button(controls,"Disconnect",v->close("Disconnected. Cached adventure is available."));
        LinearLayout tabs=row(root);
        button(tabs,"Hero",v->{page=0;render();});button(tabs,"Journal",v->{page=1;render();});
        button(tabs,"Quest",v->{page=2;render();});button(tabs,"World",v->{page=3;render();});button(tabs,"Life",v->{page=4;render();});
        ScrollView scroll=new ScrollView(this);root.addView(scroll,new LinearLayout.LayoutParams(-1,0,1));
        body=new LinearLayout(this);body.setOrientation(1);scroll.addView(body);
        render();handler.post(poll);
    }
    int dp(float n){return (int)(n*getResources().getDisplayMetrics().density+.5f);}
    TextView text(String s,int size,int color){TextView t=new TextView(this);t.setText(s);t.setTextSize(size);t.setTextColor(color);t.setPadding(0,dp(4),0,dp(4));return t;}
    void line(String s,int size,int color){TextView t=text(s,size,color);if(size>=19)t.setTypeface(Typeface.SERIF,Typeface.BOLD);body.addView(t);}
    void section(String label){TextView t=text(label,19,GOLD);t.setTypeface(Typeface.SERIF,Typeface.BOLD);t.setPadding(dp(12),dp(10),dp(12),dp(7));t.setBackgroundColor(PANEL);LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.topMargin=dp(14);body.addView(t,lp);}
    LinearLayout row(LinearLayout parent){LinearLayout r=new LinearLayout(this);r.setOrientation(0);parent.addView(r,new LinearLayout.LayoutParams(-1,-2));return r;}
    Button button(LinearLayout parent,String label,View.OnClickListener click){
        Button b=new Button(this);b.setAllCaps(false);b.setText(label);b.setTextColor(INK);b.setBackgroundTintList(android.content.res.ColorStateList.valueOf(PANEL));b.setOnClickListener(click);
        LinearLayout.LayoutParams l=new LinearLayout.LayoutParams(0,-2,1);l.setMargins(dp(2),dp(2),dp(2),dp(2));parent.addView(b,l);return b;
    }
    String s(String k){return state.optString(k,"—");}
    long pending(){return state.optLong("pending",0);}
    void restoreMaze(){
        String key=address+":"+state.optLong("world",0)+":"+pending()+":"+state.optLong("mazeSeed",0);
        if(pending()==0){maze=null;path="";questKey="";return;}
        if(!key.equals(questKey)){questKey=key;maze=new Maze(state.optLong("mazeSeed"));path=local.getString("path:"+key,"");if(!result().valid)path="";}
    }
    void storePath(){local.edit().putString("path:"+questKey,path).apply();}
    void render(){
        if(body==null)return;
        status.setText((connected?"Connected • ":"Offline • ")+notice);
        connect.setEnabled(!connected);disconnect.setEnabled(socket!=null);
        body.removeAllViews();
        if(page==2){renderRuin();return;}
        if(!state.has("name")){line("No adventure synchronized yet.",18,INK);line("Pair Pocket Adventurer, then connect to read your character.",15,MUTED);return;}
        if(page==3){renderWorld();return;}
        if(page==4){renderLife();return;}
        if(page==1){
            section("Travel journal");
            JSONArray j=state.optJSONArray("journal");if(j!=null)for(int i=0;i<j.length();i++)line(j.optString(i),16,INK);
            return;
        }
        line(s("name"),26,GOLD);if(state.has("generation"))line(s("title")+" • Age "+s("age")+" • Generation "+s("generation"),16,GOLD);line(s("background")+" • Level "+s("level")+" • Day "+s("day"),15,MUTED);
        line(s("location"),19,INK);line(s("season")+" • "+s("weather")+" • "+s("temperature")+" °C",14,GOLD);line(s("event")+" / "+s("goal"),15,MUTED);
        line("HP "+s("hp")+"/"+s("maxHP")+"    XP "+s("xp")+"    Gold "+s("gold")+"    Food "+s("food"),17,INK);
        ProgressBar hp=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);hp.setMax(state.optInt("maxHP",1));hp.setProgress(state.optInt("hp"));body.addView(hp);
        section("Local atlas");body.addView(new WorldView(),new LinearLayout.LayoutParams(-1,dp(246)));
        line("Forest · Plains · Marsh · Hills · Ruins · Village • Green outline: estate",12,MUTED);
        section("Equipment");
        line(state.optString("weaponTitle",s("weapon"))+" • "+s("weaponCondition")+"% condition",17,INK);
        line(state.optString("armorTitle",s("armor"))+" • "+s("armorCondition")+"% condition",17,INK);
        line("Charm: "+s("charm")+"  •  Quality "+s("weaponQuality")+"/"+s("armorQuality"),14,MUTED);
        line("Acquired on days "+s("weaponDay")+" / "+s("armorDay"),13,MUTED);
        line("Courage "+s("courage")+"  Curiosity "+s("curiosity")+"  Caution "+s("caution")+"  Greed "+s("greed"),15,INK);
        line("Victories "+s("wins")+" · Relics "+s("relics")+" · Ruins "+s("ruins")+" · Avoided "+s("avoids"),15,MUTED);
        section("Guardian commands");line("Current advice: "+s("advice"),14,MUTED);
        LinearLayout r=row(body);advice(r,"Explore",0);advice(r,"Camp",1);advice(r,"Forage",2);
        r=row(body);advice(r,"Go home",3);advice(r,"Seek ruin",4);advice(r,"Seek town",5);
        r=row(body);button(r,"Save now",v->send("SAVE")).setEnabled(connected);button(r,"Refresh",v->send("GET")).setEnabled(connected);
        if(pending()!=0){line(Challenge.NAMES[kind()]+" awaits your expedition.",18,GOLD);button(row(body),"Open expedition",v->{page=2;render();});}
    }
    void advice(LinearLayout r,String l,int n){button(r,l,v->send("ADVICE "+n)).setEnabled(connected&&state.optInt("retired")==0&&(n!=4||pending()==0));}
    void renderLife(){
        section("A life worth following");
        if(!state.has("generation")){line("Update the ESP32 to v0.7 to unlock the lifetime journal.",16,MUTED);return;}
        line(s("name"),25,GOLD);line(s("title")+" • Age "+s("age")+" • Generation "+s("generation"),17,INK);
        if(state.optInt("retired")==1)line("Retired at home. "+(pending()!=0?"A pending expedition must be claimed before succession.":"The next heir will begin after five in-game days."),15,GOLD);
        section("Ambition");
        line(s("ambition")+" ("+s("ambitionProgress")+"/"+s("ambitionTarget")+")",17,INK);
        line("Ambitions achieved: "+s("ambitionsDone"),14,MUTED);
        section("Estate & companions");
        line(s("home")+" • "+s("homeX")+", "+s("homeY"),18,GOLD);
        line("Pet: "+s("pet")+" • Bond "+s("petBond")+"/100",16,INK);
        line("Traveling companion: "+s("companion"),16,INK);
        section("Legacy choices");
        line("A year lasts 120 simulated days. Retirement becomes available at age 50.",14,MUTED);
        if(state.optInt("retireAdvice")==1)line("Retirement suggested. Your adventurer is traveling home.",14,GOLD);
        button(row(body),"Suggest retirement",v->new AlertDialog.Builder(this).setTitle("Suggest retirement?").setMessage("Your adventurer will make their way home. Existing expeditions remain available.").setNegativeButton("Cancel",null).setPositiveButton("Suggest",(a,b)->send("RETIRE")).show()).setEnabled(connected&&state.optInt("retireEligible")==1&&state.optInt("retired")==0);
        button(row(body),"Begin next generation",v->new AlertDialog.Builder(this).setTitle("Begin a new life?").setMessage("Archive the retired adventurer and begin their trained successor. The world and estate stay.").setNegativeButton("Cancel",null).setPositiveButton("Begin",(a,b)->send("HEIR")).show()).setEnabled(connected&&state.optInt("successorReady")==1);
        section("Lifetime milestones");JSONArray marks=state.optJSONArray("life");
        if(marks!=null)for(int i=0;i<marks.length();i++){JSONObject m=marks.optJSONObject(i);if(m!=null)line("G"+m.optInt("generation")+" D"+m.optLong("day")+" · "+m.optString("event"),15,INK);}
        section("Family chronicle");JSONArray past=state.optJSONArray("legacy");
        if(past==null||past.length()==0)line("No retired adventurers yet.",15,MUTED);
        else for(int i=0;i<past.length();i++){JSONObject r=past.optJSONObject(i);if(r==null)continue;
            line(r.optString("name")+" • Generation "+r.optInt("generation"),19,GOLD);
            line("Age "+r.optInt("age")+" · Level "+r.optInt("level")+" · Days "+r.optLong("start")+"–"+r.optLong("end"),15,MUTED);
            line("Victories "+r.optInt("wins")+" · Relics "+r.optInt("relics")+" · Quests "+r.optInt("quests")+" · Ambitions "+r.optInt("ambitions"),14,INK);
        }
    }
    void renderWorld(){
        section("Living world");line(s("season")+" / "+s("weather")+" / "+s("temperature")+" °C",17,INK);
        line("Quests fulfilled "+s("questsDone")+"   NPCs met "+s("met")+"   Chains "+s("chainsDone"),14,MUTED);line("Traveling companion: "+s("companion"),16,INK);
        section("Active quest");
        if(state.optInt("questActive")==1){line(s("quest")+(state.optInt("chainStage")>0?" • Stage "+s("chainStage")+"/3":""),18,INK);line(s("questProgress")+"/"+s("questTarget")+" • Return to "+s("questX")+", "+s("questY"),15,GOLD);}
        else line("No current quest.",15,MUTED);
        section("Settlements & relationships");JSONArray towns=state.optJSONArray("towns");
        if(towns==null||towns.length()==0){line("Your adventurer has not visited a recorded settlement yet.",15,MUTED);return;}
        for(int i=0;i<towns.length();i++){
            JSONObject t=towns.optJSONObject(i);if(t==null)continue;
            int rep=t.optInt("reputation");
            line(t.optString("name")+" ("+t.optInt("x")+", "+t.optInt("y")+")",19,GOLD);
            line(t.optString("npc")+" • "+(rep>=8?"Friend":rep<0?"Wary":"Acquaintance")+" ("+rep+")",16,INK);
            line("Visits "+t.optInt("visits")+"  Supply "+t.optInt("stock")+"/30  Last seen D"+t.optLong("day"),13,MUTED);
        }
    }
    void renderRuin(){
        if(maze==null){section("Expeditions");line("No unfinished expedition.",18,INK);line("Choose Enter at a ruin to unlock one. Your adventurer keeps traveling.",15,MUTED);return;}
        section(Challenge.NAMES[kind()]);
        line("Ruin ("+s("ruinX")+", "+s("ruinY")+") · Day "+s("ruinDay"),14,MUTED);
        if(kind()==0){
            int[] pos=maze.replay(path);
            line("Find all three runes, then reach the gate. "+Integer.bitCount(pos[1])+"/3 runes.",16,INK);
            body.addView(new MazeView(),new LinearLayout.LayoutParams(-1,dp(286)));
            if(!maze.solved(path)){
                LinearLayout r=row(body);button(r,"North",v->step(0));
                r=row(body);button(r,"West",v->step(3));button(r,"South",v->step(2));button(r,"East",v->step(1));
            }
        }else renderChallenge();
        if(result().won){
            line("Expedition cleared! "+(connected?"Claim your rewards.":"Reconnect to claim rewards."),17,GOLD);
            button(row(body),"Claim rewards",v->send("COMPLETE "+pending()+" "+s("mazeSeed")+" "+path)).setEnabled(connected);
        }
        LinearLayout r=row(body);button(r,"Undo",v->{if(!path.isEmpty()){path=path.substring(0,path.length()-1);storePath();render();}});
        button(r,"Restart",v->{path="";storePath();render();});
        line("Progress is stored on this phone. "+path.length()+"/192 moves.",13,MUTED);
    }
    void action(LinearLayout r,String label,char c){button(r,label,v->append(c));}
    void append(char c){
        if(path.length()>=192){notice="Move limit reached. Undo or restart.";render();return;}
        String next=path+c;
        if(!Challenge.replay(kind(),mazeSeed(),state.optInt("attack"),state.optInt("defense"),next).valid){notice="That action cannot be used now.";render();return;}
        path=next;storePath();render();
    }
    void renderChallenge(){
        Challenge.Result q=result();int k=kind();long seed=mazeSeed();
        if(q.won)return;
        if(k==1){
            String[] glyph={"Sun","Moon","Star","Root"};
            line("Translate six runes using the inscription: alternate +1 and +2, wrapping after Root.",16,INK);
            line("Order: Sun → Moon → Star → Root → Sun",14,MUTED);
            line("Inscription "+(q.progress+1)+"/6: "+glyph[Challenge.rune(seed,q.progress)]+"  •  shift "+(1+q.progress%2),22,GOLD);
            LinearLayout r=row(body);for(int i=0;i<4;i++)action(r,glyph[i],(char)('0'+i));
        }else if(k==2){
            line("Set the three clockwork dials (0–5). Values wrap around.",16,INK);
            int a=Challenge.lock(seed,0),b=Challenge.lock(seed,1),c=Challenge.lock(seed,2);
            line("A = "+a+" • B = A + "+((b-a+6)%6)+" • C = B + "+((c-b+6)%6),18,GOLD);
            LinearLayout r=row(body);for(int i=0;i<3;i++)action(r,((char)('A'+i))+": "+q.tumblers[i],(char)('A'+i));
            line("Correct dials: "+q.progress+"/3",16,MUTED);
        }else if(k==3){
            line("Guardian health "+Math.max(0,q.enemy)+"  •  Your health "+Math.max(0,q.hp),20,GOLD);
            line("Your expedition uses the gear you carried on entry.",14,MUTED);
            if(q.hp<=0){line("Defeated. Undo or restart the duel.",17,INK);return;}
            String[] cue={"The guardian raises its blade.","The guardian prepares a sweeping blow.","The guardian exposes its weak point."};
            line(cue[Challenge.boss(seed,q.progress)],20,INK);
            line("Guard against strikes, dodge sweeps, attack openings.",14,MUTED);
            LinearLayout r=row(body);action(r,"Attack",'A');action(r,"Guard",'G');action(r,"Dodge",'D');
        }else if(k==4){
            line("Reel six times while keeping line tension in the safe range 1–6. Reel raises it by 2; ease lowers it by 2.",16,INK);
            String[] cue={"Incoming slack (−1)","Steady current (0)","Incoming surge (+1)"};
            line(cue[Challenge.fish(seed,q.turn)],20,GOLD);
            line("Tension "+q.energy+"/6  •  Catch progress "+q.progress+"/6",17,MUTED);
            LinearLayout r=row(body);action(r,"Reel",'0');action(r,"Ease",'1');action(r,"Hold",'2');
        }else if(k==5){
            line("Temper the relic through five hammer strikes. Match the requested heat before each strike.",16,INK);
            line("Heat "+q.energy+"/6  •  Target "+Challenge.forge(seed,q.progress),24,GOLD);
            line("Strikes "+q.progress+"/5",16,MUTED);
            LinearLayout r=row(body);action(r,"Heat",'H');action(r,"Cool",'C');action(r,"Hammer",'S');
        }
    }
    void step(int d){
        int p=maze.replay(path)[0];if(path.length()>=192){notice="Move limit reached. Undo or restart.";render();return;}
        if((maze.open[p]&(1<<d))==0)return;
        path+="NESW".charAt(d);storePath();render();
    }
    class WorldView extends View {
        Paint p=new Paint(3);WorldView(){super(MainActivity.this);}
        @Override protected void onDraw(Canvas c){super.onDraw(c);String map=s("map");if(map.length()!=81)return;
            int[] colors={0xff3b7451,0xff83985f,0xff456c70,0xff9b855a,0xff90758c,0xffd5b47e};float cell=Math.min(getWidth(),getHeight())/9f,ox=(getWidth()-cell*9)/2;
            for(int i=0;i<81;i++){int t=map.charAt(i)-'0';if(t<0||t>5)continue;p.setColor(colors[t]);p.setStyle(Paint.Style.FILL);float x=ox+(i%9)*cell,y=(i/9)*cell;c.drawRect(x+1,y+1,x+cell-1,y+cell-1,p);
                p.setColor(0x80302621);
                float cx=x+cell/2,cy=y+cell/2;
                if(t==0||t==3){android.graphics.Path shape=new android.graphics.Path();shape.moveTo(cx,cy-cell*.32f);shape.lineTo(cx-cell*.26f,cy+cell*.25f);shape.lineTo(cx+cell*.26f,cy+cell*.25f);shape.close();c.drawPath(shape,p);}
                else if(t==4||t==5){c.drawRect(cx-cell*.2f,cy-cell*.2f,cx+cell*.2f,cy+cell*.25f,p);}
                else if(t==2){c.drawLine(x+cell*.18f,cy,x+cell*.82f,cy,p);}
            }
            if(state.optInt("homeLevel")>0){
                int hx=state.optInt("homeX")-state.optInt("x")+4,hy=state.optInt("homeY")-state.optInt("y")+4;
                if(hx>=0&&hx<9&&hy>=0&&hy<9){p.setColor(0xffC4E7AC);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(dp(2));c.drawRect(ox+hx*cell+3,hy*cell+3,ox+(hx+1)*cell-3,(hy+1)*cell-3,p);}
            }
            p.setColor(GOLD);p.setStrokeWidth(dp(3));p.setStyle(Paint.Style.STROKE);c.drawRect(ox+4*cell+1,4*cell+1,ox+5*cell-1,5*cell-1,p);
        }
    }
    class MazeView extends View {
        Paint p=new Paint(3);MazeView(){super(MainActivity.this);}
        void color(int color){p.setColor(color);p.setStyle(Paint.Style.FILL);}
        @Override protected void onDraw(Canvas c){super.onDraw(c);float cell=Math.min(getWidth(),getHeight())/5f,ox=(getWidth()-5*cell)/2;
            int[] a=maze.replay(path);
            for(int i=0;i<25;i++){
                float x=ox+(i%5)*cell,y=(i/5)*cell;
                color(i%2==0?0xff36423d:0xff293731);c.drawRect(x,y,x+cell,y+cell,p);
                color(0xff48554b);c.drawRect(x+cell*.12f,y+cell*.12f,x+cell*.88f,y+cell*.16f,p);
                color(0xffa7a18d);p.setStrokeWidth(dp(3));p.setStrokeCap(Paint.Cap.SQUARE);
                if((maze.open[i]&1)==0)c.drawLine(x,y,x+cell,y,p);
                if((maze.open[i]&2)==0)c.drawLine(x+cell,y,x+cell,y+cell,p);
                if((maze.open[i]&4)==0)c.drawLine(x,y+cell,x+cell,y+cell,p);
                if((maze.open[i]&8)==0)c.drawLine(x,y,x,y+cell,p);
                if(i==24){color(a[1]==7?0xff8bc290:0xff7e5f45);c.drawRect(x+cell*.27f,y+cell*.27f,x+cell*.73f,y+cell*.73f,p);}
                for(int k=0;k<3;k++)if(maze.keys[k]==i&&(a[1]&(1<<k))==0){color(GOLD);c.drawCircle(x+cell*.5f,y+cell*.5f,cell*.16f,p);}
                if(a[0]==i){color(0xfff6f1de);c.drawCircle(x+cell*.5f,y+cell*.5f,cell*.23f,p);}
            }
        }
    }
    boolean allowed(){return Build.VERSION.SDK_INT<31||checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT)==PackageManager.PERMISSION_GRANTED;}
    void pickDevice(){
        if(!allowed()){requestPermissions(new String[]{Manifest.permission.BLUETOOTH_CONNECT},1);return;}
        BluetoothManager m=getSystemService(BluetoothManager.class);BluetoothAdapter a=m==null?null:m.getAdapter();
        if(a==null||!a.isEnabled()){notice="Enable Bluetooth first.";render();return;}
        ArrayList<BluetoothDevice> devices=new ArrayList<>(a.getBondedDevices());String[] labels=new String[devices.size()];
        if(devices.isEmpty()){notice="Pair Pocket Adventurer in Android settings first.";render();return;}
        for(int i=0;i<labels.length;i++)labels[i]=devices.get(i).getName()+"  •  "+devices.get(i).getAddress();
        new AlertDialog.Builder(this).setTitle("Select paired ESP32").setItems(labels,(d,i)->open(devices.get(i))).show();
    }
    @Override public void onRequestPermissionsResult(int r,String[] p,int[] grants){super.onRequestPermissionsResult(r,p,grants);if(r==1&&allowed())pickDevice();}
    void open(BluetoothDevice dev){
        close("Connecting…");final int token=++session;
        notice="Connecting to "+dev.getName()+"…";render();
        new Thread(()->{
            BluetoothSocket sk=null;
            try{
                sk=dev.createRfcommSocketToServiceRecord(SPP);if(token!=session){sk.close();return;}socket=sk;sk.connect();
                if(token!=session){sk.close();return;}
                final BluetoothSocket active=sk;
                runOnUiThread(()->{if(token!=session)return;connected=true;String addr=dev.getAddress();if(!address.equals(addr)){state=new JSONObject();questKey="";maze=null;path="";}address=addr;notice="Reading adventurer…";render();send("GET");});
                BufferedReader input=new BufferedReader(new InputStreamReader(active.getInputStream(),StandardCharsets.UTF_8));
                for(String l;(l=input.readLine())!=null;){final String message=l;runOnUiThread(()->{if(token==session)receive(message);});}
                throw new IOException("Link closed");
            }catch(Exception e){runOnUiThread(()->{if(token==session)close("Connection ended: "+e.getMessage());});}
            finally{if(sk!=null)try{sk.close();}catch(IOException ignored){}}
        },"esp32-reader").start();
    }
    void receive(String message){
        if(message.startsWith("{")){
            try{
                JSONObject next=new JSONObject(message);if(next.optInt("v")!=3)throw new JSONException("Firmware protocol mismatch");
                String oldKey=questKey;state=next;restoreMaze();
                SharedPreferences.Editor edit=local.edit().putString("address",address).putString("snapshot",message);
                if(!oldKey.isEmpty()&&!oldKey.equals(questKey))edit.remove("path:"+oldKey);
                edit.apply();if(notice.startsWith("Reading"))notice="Live adventure";
                if(page==2&&oldKey.equals(questKey)&&!oldKey.isEmpty()){status.setText((connected?"Connected • ":"Offline • ")+notice);return;}
            }catch(JSONException e){notice="Invalid adventure snapshot.";}
        }else if(message.startsWith("OK|")||message.startsWith("ERR|"))notice=message.substring(3);
        render();
    }
    void send(String cmd){
        if(!connected){notice="Connect first.";render();return;}
        final BluetoothSocket sk=socket;final int token=session;
        writer.execute(()->{try{if(sk!=null&&token==session){sk.getOutputStream().write((cmd+"\n").getBytes(StandardCharsets.US_ASCII));sk.getOutputStream().flush();}}catch(IOException e){runOnUiThread(()->{if(token==session)close("Connection lost.");});}});
    }
    void close(String msg){++session;connected=false;BluetoothSocket old=socket;socket=null;if(old!=null)try{old.close();}catch(IOException ignored){}notice=msg;render();}
    @Override protected void onDestroy(){handler.removeCallbacks(poll);close("Disconnected");writer.shutdownNow();super.onDestroy();}
}
