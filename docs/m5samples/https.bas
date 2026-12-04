NEW
10 CLS:?"FETCHING..."
20 ?"MJ GETS mj.micutil.com/index.txt"
30 T=0
40 @LOOP
50 K=INKEY()
60 IF K ?CHR$(K);:T=0:GOTO @LOOP
70 T=T+1:IF T<80 WAIT 2:GOTO @LOOP
80 ?"":?"--- DONE ---"
