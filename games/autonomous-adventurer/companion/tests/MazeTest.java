import org.esp32games.adventurer.Maze;
class MazeTest {
    public static void main(String[] args){
        for(long seed=0;seed<100;seed++){
            Maze m=new Maze((seed*123456789L)&0xffffffffL);
            for(int n:m.open)System.out.printf("%x",n);
            System.out.printf(" %d %d %d%n",m.keys[0],m.keys[1],m.keys[2]);
            if(m.replay("???")!=null)throw new AssertionError();
        }
    }
}
