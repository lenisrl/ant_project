# Usage : gnuplot scripts/evolution.gp (depuis la racine, après une simulation)
# Produit evolution.png à partir de evolution.txt.

set terminal png size 1400,1000
set output "evolution.png"
set key outside right top
set grid
set xlabel "Jour"

set multiplot layout 2,2 title "Evolution de la colonie"

set title "Population par type"
plot "evolution.txt" using 2:3 with lines title "total", \
     "" using 2:6 with lines title "ouvrieres mineures", \
     "" using 2:7 with lines title "ouvrieres majeures", \
     "" using 2:8 with lines title "eclaireurs", \
     "" using 2:9 with lines title "soldats"

set title "Nourriture"
plot "evolution.txt" using 2:4 with lines title "stock de la colonie", \
     "" using 2:16 with lines title "nourriture rapportee (cumul)"

set title "Esclavagistes (cumuls)"
plot "evolution.txt" using 2:10 with lines title "presents", \
     "" using 2:12 with lines title "larves volees", \
     "" using 2:13 with lines title "larves sauvees", \
     "" using 2:14 with lines title "tues", \
     "" using 2:15 with lines title "enfuis"

set title "Terrain"
set y2tics
plot "evolution.txt" using 2:18 with lines title "cases explorees", \
     "" using 2:5 axes x1y2 with lines title "pheromones (axe droit)"

unset multiplot
