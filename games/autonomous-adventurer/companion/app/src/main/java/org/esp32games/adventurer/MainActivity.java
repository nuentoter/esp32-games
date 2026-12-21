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
    static final int BG=0xff101a1c,PANEL=0xff20302e,INK=0xffe7dfcc,GOLD=0xffe6c180,MUTED=0xffa6b6ae;
    static final UUID SPP=UUID.fromString("00001101-0000-1000-8000-00805f9b34fb");
    final Handler handler=new Handler(Looper.getMainLooper());
    final ExecutorService writer=Executors.newSingleThreadExecutor();
    volatile BluetoothSocket socket; volatile boolean connected; volatile int session;
    SharedPreferences local; JSONObject state=new JSONObject();
    String address="",path="",questKey="",notice="Pair your ESP32 in Bluetooth settings.";
    LinearLayout root,body; TextView status; Button connect,disconnect;
    int page=0; Maze maze;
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
        TextView title=text("Pocket Adventurer",25,GOLD);root.addView(title);
        status=text("",13,MUTED);root.addView(status);
        LinearLayout controls=row(root);
        connect=button(controls,"Connect",v->pickDevice());
        button(controls,"Pair",v->startActivity(new Intent(Settings.ACTION_BLUETOOTH_SETTINGS)));
        disconnect=button(controls,"Disconnect",v->close("Disconnected. Cached adventure is available."));
        LinearLayout tabs=row(root);
        button(tabs,"Adventure",v->{page=0;render();});button(tabs,"Journal",v->{page=1;render();});
        button(tabs,"Ruin",v->{page=2;render();});
        ScrollView scroll=new ScrollView(this);root.addView(scroll,new LinearLayout.LayoutParams(-1,0,1));
        body=new LinearLayout(this);body.setOrientation(1);scroll.addView(body);
        render();handler.post(poll);
    }
    int dp(float n){return (int)(n*getResources().getDisplayMetrics().density+.5f);}
    TextView text(String s,int size,int color){TextView t=new TextView(this);t.setText(s);t.setTextSize(size);t.setTextColor(color);t.setPadding(0,dp(4),0,dp(4));return t;}
    void line(String s,int size,int color){body.addView(text(s,size,color));}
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
        if(!key.equals(questKey)){questKey=key;maze=new Maze(state.optLong("mazeSeed"));path=local.getString("path:"+key,"");if(maze.replay(path)==null)path="";}
    }
    void storePath(){local.edit().putString("path:"+questKey,path).apply();}
    void render(){
        if(body==null)return;
        status.setText((connected?"Connected • ":"Offline • ")+notice);
        connect.setEnabled(!connected);disconnect.setEnabled(socket!=null);
        body.removeAllViews();
        if(page==2){renderRuin();return;}
        if(!state.has("name")){line("No adventure synchronized yet.",18,INK);line("Pair Pocket Adventurer, then connect to read your character.",15,MUTED);return;}
        if(page==1){
            line("Travel journal",23,GOLD);
            JSONArray j=state.optJSONArray("journal");if(j!=null)for(int i=0;i<j.length();i++)line(j.optString(i),16,INK);
            return;
        }
        line(s("name"),26,GOLD);line(s("background")+" • Level "+s("level")+" • Day "+s("day"),15,MUTED);
        line(s("location"),19,INK);line(s("event")+" / "+s("goal"),15,MUTED);
        line("HP "+s("hp")+"/"+s("maxHP")+"    XP "+s("xp")+"    Gold "+s("gold")+"    Food "+s("food"),17,INK);
        ProgressBar hp=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);hp.setMax(state.optInt("maxHP",1));hp.setProgress(state.optInt("hp"));body.addView(hp);
        line("Local map",19,GOLD);body.addView(new WorldView(),new LinearLayout.LayoutParams(-1,dp(246)));
        line("Forest · Plains · Marsh · Hills · Ruins · Village",12,MUTED);
        line("Equipment",19,GOLD);line(s("weapon")+" / "+s("armor")+" / "+s("charm"),16,INK);
        line("Courage "+s("courage")+"  Curiosity "+s("curiosity")+"  Caution "+s("caution")+"  Greed "+s("greed"),15,INK);
        line("Victories "+s("wins")+" · Relics "+s("relics")+" · Ruins "+s("ruins")+" · Avoided "+s("avoids"),15,MUTED);
        line("Guardian commands",19,GOLD);line("Current advice: "+s("advice"),14,MUTED);
        LinearLayout r=row(body);advice(r,"Explore",0);advice(r,"Camp",1);advice(r,"Forage",2);
        r=row(body);advice(r,"Go home",3);advice(r,"Seek ruin",4);advice(r,"Seek town",5);
        r=row(body);button(r,"Save now",v->send("SAVE")).setEnabled(connected);button(r,"Refresh",v->send("GET")).setEnabled(connected);
        if(pending()!=0){line("A ruin awaits your expedition.",18,GOLD);button(row(body),"Open expedition",v->{page=2;render();});}
    }
    void advice(LinearLayout r,String l,int n){button(r,l,v->send("ADVICE "+n)).setEnabled(connected&&(n!=4||pending()==0));}
    void renderRuin(){
        line("The Rune Vault",25,GOLD);
        if(maze==null){line("No unfinished ruin.",18,INK);line("When your adventurer chooses Enter at a ruin, synchronize the phone to unlock an expedition.",15,MUTED);return;}
        line("Ruin ("+s("ruinX")+", "+s("ruinY")+") · Day "+s("ruinDay"),14,MUTED);
        int[] pos=maze.replay(path);boolean win=maze.solved(path);
        line("Find all three runes, then reach the gate. "+Integer.bitCount(pos[1])+"/3 runes.",16,INK);
        body.addView(new MazeView(),new LinearLayout.LayoutParams(-1,dp(286)));
        if(win){line("Vault cleared! "+(connected?"Send your route to claim rewards.":"Reconnect to claim rewards."),17,GOLD);button(row(body),"Claim rewards",v->send("COMPLETE "+pending()+" "+s("mazeSeed")+" "+path)).setEnabled(connected);}
        else{
            LinearLayout r=row(body);button(r,"North",v->step(0));
            r=row(body);button(r,"West",v->step(3));button(r,"South",v->step(2));button(r,"East",v->step(1));
        }
        LinearLayout r=row(body);button(r,"Undo",v->{if(!path.isEmpty()){path=path.substring(0,path.length()-1);storePath();render();}});
        button(r,"Restart",v->{path="";storePath();render();});
        line("Progress is stored on this phone. "+path.length()+"/192 moves.",13,MUTED);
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
            for(int i=0;i<81;i++){int t=map.charAt(i)-'0';if(t<0||t>5)continue;p.setColor(colors[t]);p.setStyle(Paint.Style.FILL);float x=ox+(i%9)*cell,y=(i/9)*cell;c.drawRect(x+1,y+1,x+cell-1,y+cell-1,p);}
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
                color(PANEL);c.drawRect(x,y,x+cell,y+cell,p);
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
