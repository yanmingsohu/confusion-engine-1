
set infile=../_build/filament.conf/filament/generated/material/*.*
set outfile=confusion-engine-data/material

cp -fuv %infile% %outfile%
pause