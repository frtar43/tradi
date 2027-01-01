# Tradi - Une application GTK4

Tradi est destiné aux catholiques qui désirent augmenter leur foi.


## Présentation
Ayant été catholique moderniste et traditionaliste, j'ai pensé faire ce logiciel
dans le but de parfaire les connaissances des Psaumes, prières, Papes, Gregorien,
révélations privées, mystères de foi, et du petit catéchisme. Si quelqu'un se sert
de ce logiciel chaque jour, il fera de grands progrès et il aura de la bonne terre.
Ce gratuitiel sert prouve que tous les catholiques ont la même base de foi.

## Compilation
Mettre tous les documents pdf, txt html et tradi.db à côté de l'exécutable tradi.exe.

## Dépendances Linux
sudo apt update
sudo apt install -y \
  gstreamer1.0-tools \
  gstreamer1.0-plugins-base \
  gstreamer1.0-plugins-good \
  gstreamer1.0-plugins-bad \
  gstreamer1.0-plugins-ugly \
  gstreamer1.0-libav \
  libgstreamer1.0-dev \
  libgstreamer-plugins-base1.0-dev


### Avec Code::Blocks
1. Ouvrez le fichier `tradi.cbp` dans Code::Blocks.
2. Assurez-vous que les options du compilateur contiennent les flags GTK4 :
   - *Compiler Flags* : `` `pkg-config --cflags gtk4` ``
   - *Linker Flags* : `` `pkg-config --libs gtk4` ``
3. Compilez en mode **Release** (`F9` ou *Build and run*).

### En ligne de commande (GCC)
``bash
gcc -O2 src/tradi.c $(pkg-config --cflags --libs gtk4) -lsqlite3 -Igstreamer-1.0 -o 
tradi ./tradi.exe

## Licence
Ce travail de transcription et de correction est mis à 
disposition selon les termes de la licence 
[CC0 1.0 Universelle (Domaine Public)](LICENSE). 
Vous pouvez copier, modifier, distribuer et utiliser ces données, 
même à des fins commerciales, sans demander d'autorisation.
