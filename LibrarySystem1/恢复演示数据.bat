@echo off
echo ============================================
echo  Restore demo data
echo  Close the running program first.
echo  Source: data_defense\  (books/users/records)
echo ============================================
pause
copy /y "%~dp0data_defense\books.txt"   "%~dp0books.txt"   >nul
copy /y "%~dp0data_defense\users.txt"   "%~dp0users.txt"   >nul
copy /y "%~dp0data_defense\records.txt" "%~dp0records.txt" >nul
echo.
echo Done. You can run the program again.
echo Resource lines in books.txt:
find /c /v "" "%~dp0books.txt"
pause