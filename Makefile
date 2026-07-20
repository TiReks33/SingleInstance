default: single_instance

single_instance: single_instance.c count_time_lib.o strings_vector_lib.o  
#	gcc single_instance.c count_time_lib.o strings_vector_lib.o -o single_instance -fsanitize=address -static-libasan -g
	gcc single_instance.c count_time_lib.o strings_vector_lib.o -o single_instance

clean:
	-@rm -f single_instance 2>/dev/null



