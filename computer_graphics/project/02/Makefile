EXPERIMENTS := src/part3-practice/01-transform src/part3-practice/02-line-polyline \
	src/part3-practice/03-weiler-atherton src/part3-practice/04-opengl-observation \
	src/part4-task/01-sutherland-hodgman
TASK := src/part4-task/01-sutherland-hodgman/build/sutherland-hodgman
REPORT_SOURCES := src/common/geometry.hpp src/common/polygon_clip.hpp \
	src/common/ui.hpp src/common/program.mk \
	src/part4-task/01-sutherland-hodgman/main.cpp \
	src/part4-task/01-sutherland-hodgman/Makefile
REPORT_IMAGES := $(wildcard docs/report/assets/*.png)
.PHONY: all programs run check check-window trace report evidence package verify-package clean
all: programs
programs: $(EXPERIMENTS)
$(EXPERIMENTS): FORCE
	$(MAKE) -C $@
.PHONY: FORCE
FORCE:
run: programs
	./$(TASK)
check:
	$(MAKE) -C src/verification check
check-window: programs
	$(MAKE) -C src/part3-practice/01-transform check-window
	$(MAKE) -C src/part3-practice/02-line-polyline check-window
	$(MAKE) -C src/part3-practice/03-weiler-atherton check-window
	$(MAKE) -C src/part3-practice/04-opengl-observation check-window
	$(MAKE) -C src/part4-task/01-sutherland-hodgman check-window
trace: programs
	./$(TASK) --trace
evidence: programs
	mkdir -p build/captures
	./$(TASK) --stage 1 --capture build/captures/stage-1.ppm
	./$(TASK) --stage 2 --capture build/captures/stage-2.ppm
	./$(TASK) --stage 3 --capture build/captures/stage-3.ppm
	./$(TASK) --stage 4 --capture build/captures/stage-4.ppm
	sips -s format png build/captures/stage-1.ppm --out docs/report/assets/stage-1.png
	sips -s format png build/captures/stage-2.ppm --out docs/report/assets/stage-2.png
	sips -s format png build/captures/stage-3.ppm --out docs/report/assets/stage-3.png
	sips -s format png build/captures/stage-4.ppm --out docs/report/assets/stage-4.png
report: docs/report/report.pdf
docs/report/report.pdf: docs/report/report.tex $(REPORT_IMAGES) $(REPORT_SOURCES) Makefile
	mkdir -p build/report
	cd docs/report && xelatex -interaction=nonstopmode -halt-on-error -output-directory=../../build/report report.tex
	cd docs/report && xelatex -interaction=nonstopmode -halt-on-error -output-directory=../../build/report report.tex
	cd docs/report && xelatex -interaction=nonstopmode -halt-on-error -output-directory=../../build/report report.tex
	cp build/report/report.pdf $@
package: report
	python3 docs/package.py
verify-package:
	python3 docs/package.py --verify
clean:
	$(MAKE) -C src/part3-practice/01-transform clean
	$(MAKE) -C src/part3-practice/02-line-polyline clean
	$(MAKE) -C src/part3-practice/03-weiler-atherton clean
	$(MAKE) -C src/part3-practice/04-opengl-observation clean
	$(MAKE) -C src/part4-task/01-sutherland-hodgman clean
	$(MAKE) -C src/verification clean
	rm -rf build
