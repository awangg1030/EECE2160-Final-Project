.RECIPEPREFIX := >
.PHONY: all xbox clean
all:
>$(MAKE) -C StupidSpider
clean:
>$(MAKE) -C StupidSpider clean

xbox:
>$(MAKE) -C StupidSpider xbox
