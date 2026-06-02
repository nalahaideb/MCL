exe m:
	g++ -g main.cpp
a:
	g++ -g main.cpp -fsanitize=address
	./a.out

r:
	g++ -g main.cpp
	time ./a.out
g:
	python make_graph.py
show:
	xdg-open graph.png
c:
	rm graph.txt
	rm converged.txt
	rm supernodes.txt
	rm combined.txt
	rm graph.png
	rm original_data.txt

