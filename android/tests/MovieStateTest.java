package org.tanktics.prototype;
public final class MovieStateTest {
    static int checks=0;
    static void check(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
    public static void main(String[] args){
        MoviePlaybackState state=new MoviePlaybackState();check(state.get()==0,"New movie prepares");state.pause(true);check(state.get()==4,"Background pauses even during preparation");state.ready();check(state.get()==4,"Prepared callback cannot start a background movie");state.pause(false);check(state.get()==1,"Foreground resumes the prepared movie");state.loading();check(state.get()==0,"Surface recreation requires preparation");state.ready();check(state.get()==1,"Replacement surface can resume");
        for(int terminal:new int[]{2,3,5,-1}){MoviePlaybackState s=new MoviePlaybackState();check(s.finish(terminal),"First terminal callback accepted");s.ready();s.pause(false);s.loading();check(s.get()==terminal,"Late prepare/resume cannot revive terminal request");check(!s.finish(2)&&s.get()==terminal,"Late completion cannot overwrite skip/error/quit");}
        MoviePlaybackState skipped=new MoviePlaybackState();skipped.finish(3);skipped.ready();check(skipped.get()==3,"Tap skip while preparing remains skipped");boolean invalid=false;try{new MoviePlaybackState().finish(1);}catch(IllegalArgumentException e){invalid=true;}check(invalid,"Running state is not a terminal callback");
        System.out.println(checks+" movie callback/lifecycle state checks passed");
    }
}
