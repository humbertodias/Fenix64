PROGRAM smoke;
PRIVATE md, ticks;
BEGIN
 set_mode(320,200,8);
 set_fps(30,0);
 md=load_song("game.s3m");
 play_song(md,-1);
 write(0,10,10,0,"Fenix");
 LOOP
  IF key(_7): set_mode(640,480,16); END
  ticks++;
  IF ticks >= 30: BREAK; END
  FRAME;
 END
END
