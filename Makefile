CC = gcc
LD = gcc

CFLAGS =   -lusb-1.0 -lpthread -lrt  
LDFLAGS =  -lusb-1.0 -lpthread -lrt 
INSTALL_DIR = /var/local

all :	kuhlerd kuhler_ctl  
#all :	kuhlerd kuhler_ctl kctl 


kuhlerd : src/kuhler_920.c common/inc/kuhler_920.h 
	$(CC) src/kuhler_920.c -o kuhlerd $(CFLAGS)

kuhler_ctl : src/kuhler_920_ctl.c common/inc/kuhler_920.h
	$(CC) src/kuhler_920_ctl.c -o kuhler_ctl $(CFLAGS)

#kctl : src/kctl.c common/inc/kuhler_920.h
#	$(CC) src/kctl.c -o kctl $(CFLAGS)

.PHONY:	clean

clean :  
	@rm -f ./kuhlerd
	@rm -f ./kuhler_ctl

install : kuhlerd kuhler_ctl
	@cp ./kuhlerd /var/local
	@cp ./kuhler_ctl /var/local	
	@echo "Creating kuhler group"
	@groupadd -f kuhler
	@echo "Changing group ownership of kuhlerd to kuhler group"
	@chgrp kuhler /var/local/kuhlerd
	@chgrp kuhler /var/local/kuhler_ctl
	@echo "Applying SETGID to kuhlerd -- will run as kuhler group"
	@chmod g+s /var/local/kuhlerd
	@chmod u+s /var/local/kuhlerd
	@chmod g+s /var/local/kuhler_ctl
	@echo "Done! installed to /var/local"
	@echo "Install Kuhler V4 Custom Fan Profile"
	cp ./kuhler_thresholds /etc
	@echo chmod +x /var/local/kuhlerd 
	@echo chmod +x /var/local/kuhler_ctl
	@echo chown kuhler /var/local/kuhlerd
	@echo chown kuhler /var/local/kuhler_ctl
	echo "Done!"
### Don't Error Out on 'can't find file, etc'
