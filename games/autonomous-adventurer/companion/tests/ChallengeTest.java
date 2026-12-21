package org.esp32games.adventurer;
import java.io.*;
public class ChallengeTest{
    public static void main(String[] args)throws Exception {
        try(BufferedReader reader=new BufferedReader(new FileReader(args[0]))){
            int count=0;
            for(String line;(line=reader.readLine())!=null;){
                String[] p=line.split(" ");
                int kind=Integer.parseInt(p[0]),attack=Integer.parseInt(p[2]),armor=Integer.parseInt(p[3]);long seed=Long.parseLong(p[1]);
                Challenge.Result r=Challenge.replay(kind,seed,attack,armor,p[4]);
                if(!r.valid||!r.won||Challenge.replay(kind,seed,attack,armor,"?").valid)throw new AssertionError(line);
                count++;
            }
            if(count!=500)throw new AssertionError("Expected 500 solutions, got "+count);
            System.out.println("500 cross-language challenge solutions validated");
        }
    }
}
