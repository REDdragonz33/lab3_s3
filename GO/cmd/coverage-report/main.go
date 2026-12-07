// Command coverage-report adds a file summary to the native Go coverage report.
package main

import (
	"bufio"
	_ "embed"
	"fmt"
	"html"
	"html/template"
	"log"
	"os"
	"path/filepath"
	"regexp"
	"sort"
	"strconv"
	"strings"
)

//go:embed index.html
var indexHTML string

var sourceOption = regexp.MustCompile(`<option value="(file[0-9]+)">([^<]+) \([^()]+\)</option>`)
var profileLine = regexp.MustCompile(`^(.+):([0-9]+\.[0-9]+,[0-9]+\.[0-9]+) ([0-9]+) ([0-9]+)$`)

const minimumCoverage = 85

type counts struct {
	Covered int
	Total   int
}

func (c counts) Percent() float64 {
	if c.Total == 0 {
		return 0
	}
	return 100 * float64(c.Covered) / float64(c.Total)
}

func (c counts) Level() string {
	switch {
	case c.Percent() < minimumCoverage:
		return "low"
	case c.Percent() < 90:
		return "medium"
	default:
		return "high"
	}
}

type fileCoverage struct {
	Name   string
	Anchor string
	Counts counts
}

type report struct {
	Files []fileCoverage
	Total counts
}

type blockLocation struct {
	file, positions string
}

func readProfile(path string) (map[string]counts, error) {
	file, err := os.Open(path)
	if err != nil {
		return nil, err
	}
	defer file.Close()

	lines := bufio.NewScanner(file)
	lines.Scan()
	switch lines.Text() {
	case "mode: set", "mode: count", "mode: atomic":
	default:
		return nil, fmt.Errorf("%s: invalid coverage profile header", path)
	}

	blocks := make(map[blockLocation]counts)
	for lines.Scan() {
		line := lines.Text()
		fields := profileLine.FindStringSubmatch(line)
		if fields == nil {
			return nil, fmt.Errorf("%s: invalid profile entry %q", path, line)
		}
		statements, err := strconv.Atoi(fields[3])
		if err != nil {
			return nil, err
		}
		key := blockLocation{fields[1], fields[2]}
		block, seen := blocks[key]
		if seen && block.Total != statements {
			return nil, fmt.Errorf("%s: inconsistent count for %s:%s", path, key.file, key.positions)
		}
		block.Total = statements
		if strings.TrimLeft(fields[4], "0") != "" {
			block.Covered = statements
		}
		blocks[key] = block
	}
	if err := lines.Err(); err != nil {
		return nil, err
	}

	files := make(map[string]counts)
	for location, block := range blocks {
		fileCounts := files[location.file]
		fileCounts.Total += block.Total
		fileCounts.Covered += block.Covered
		files[location.file] = fileCounts
	}
	return files, nil
}

func makeReport(directory string) (report, error) {
	files, err := readProfile(filepath.Join(directory, "coverage.out"))
	if err != nil {
		return report{}, err
	}
	source, err := os.ReadFile(filepath.Join(directory, "source.html"))
	if err != nil {
		return report{}, err
	}
	anchors := make(map[string]string)
	for _, option := range sourceOption.FindAllStringSubmatch(string(source), -1) {
		anchors[html.UnescapeString(option[2])] = option[1]
	}

	var result report
	for filename, count := range files {
		anchor, ok := anchors[filename]
		if !ok {
			return report{}, fmt.Errorf("no source link for %s", filename)
		}
		name := strings.TrimPrefix(filename, "lab2_go/")
		result.Files = append(result.Files, fileCoverage{name, anchor, count})
		result.Total.Total += count.Total
		result.Total.Covered += count.Covered
	}
	sort.Slice(result.Files, func(i, j int) bool {
		return result.Files[i].Name < result.Files[j].Name
	})
	return result, nil
}

func writeReport(directory string) error {
	result, err := makeReport(directory)
	if err != nil {
		return err
	}
	tmpl, err := template.New("index").Parse(indexHTML)
	if err != nil {
		return err
	}
	file, err := os.Create(filepath.Join(directory, "index.html"))
	if err != nil {
		return err
	}
	renderErr := tmpl.Execute(file, result)
	closeErr := file.Close()
	if renderErr != nil {
		return renderErr
	}
	if closeErr != nil {
		return closeErr
	}
	fmt.Printf("Go statement coverage: %.2f%% (%d/%d)\n", result.Total.Percent(), result.Total.Covered, result.Total.Total)
	if result.Total.Percent() < minimumCoverage {
		return fmt.Errorf("Go statement coverage %.1f%% is below %d%%", result.Total.Percent(), minimumCoverage)
	}
	return nil
}

func main() {
	log.SetFlags(0)
	if len(os.Args) != 2 {
		log.Fatalf("usage: %s <report-directory>", os.Args[0])
	}
	if err := writeReport(os.Args[1]); err != nil {
		log.Fatal(err)
	}
}
