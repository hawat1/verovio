/////////////////////////////////////////////////////////////////////////////
// Name:        iomusxml.h
// Author:      Laurent Pugin and Klaus Rettinghaus
// Created:     22/09/2015
// Copyright (c) Authors and others. All rights reserved.
// Modified for Folio, 2026-12-19: count a collapsed rest once in the measure offset of a timestamp.
// Modified for Folio, 2026-12-18: follow changes to MusicXML instrument names at system starts.
// Modified for Folio, 2026-12-18: remember source measures and the last staff definition during import.
// Modified for Folio, 2026-12-18: remember open figured-bass lines within a part.
// Modified for Folio, 2026-12: SetIDFromNode(s) and m_assignedIDs keep MusicXML ids on direction elements.
// Modified for Folio, 2026-12: offset helpers; slur and hairpin stops keep their node to give their offsets later.
// Modified for Folio, 2026-12: m_assignedIDs keeps the node that gave each id, to tell a shared child from a repeat.
// Modified for Folio, 2026-12: SetChordStemLen gives a chord the stem length its MusicXML default-y values set.
// Modified for Folio, 2026-12: slur starts keep their node; SetSlurBezier reads bezier-x/-y as slur@bezier.
// Modified for Folio, 2026-12: system and staff distances from <defaults> and from <print> in every part.
// Modified for Folio, 2026-12: ReadMusicXmlPrint takes the measure, to keep it with the one before it.
// Modified for Folio, 2026-12: SetMarkID gives a mark its element's id, or one derived from its note's id.
// Modified for Folio, 2026-12: ReadMusicXmlHarmony takes the staff offset; ConvertDegreeToText may skip hidden degrees.
// Modified for Folio, 2026-12: SetLineStartOffsets, SetLineEndOffsets, SetSpanStartOffsets and SetSpanEndOffsets.
// Modified for Folio, 2026-12: a deferred tie stop (musicxml::CloseTie) keeps its node to give its offsets later.
// Modified for Folio, 2026-12: with markFixes, the notes and octave shifts read, where each is in time, and each
//   note's voice (musicxml::TimePosition, OctaveNote, OctaveSpan), for DisplaceOctavesByTime.
// Modified for Folio, 2026-12: retain each staff's written key at later barlines.
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_IOMUSXML_H__
#define __VRV_IOMUSXML_H__

#include <map>
#include <optional>
#include <queue>
#include <set>
#include <string>
#include <vector>

//----------------------------------------------------------------------------

#include "attalternates.h"
#include "attdef.h"
#include "iobase.h"
#include "metersig.h"
#include "vrvdef.h"

//----------------------------------------------------------------------------

#include "pugixml.hpp"

namespace vrv {

class Arpeg;
class BeamSpan;
class BracketSpan;
class Clef;
class ControlElement;
class Dir;
class Dynam;
class F;
class Fermata;
class Fb;
class Gliss;
class Hairpin;
class Harm;
class InstrDef;
class KeySig;
class Label;
class LabelAbbr;
class Layer;
class LayerElement;
class Measure;
class MeterSigGrp;
class Octave;
class OffsetInterface;
class OffsetSpanningInterface;
class Pedal;
class ScoreDef;
class Section;
class Slur;
class StaffDef;
class StaffGrp;
class Tempo;
class Tie;
class Trill;

//----------------------------------------------------------------------------
// namespace for local MusicXML classes
//----------------------------------------------------------------------------

#ifndef NO_MUSICXML_SUPPORT

namespace musicxml {

    struct OpenSlur {
        OpenSlur(int measureCount, short int number, curvature_CURVEDIR curvedir, pugi::xml_node node)
        {
            m_measureCount = measureCount;
            m_number = number;
            m_curvedir = curvedir;
            m_node = node;
        }

        int m_measureCount;
        short int m_number;
        curvature_CURVEDIR m_curvedir;
        /* The <slur type="start">, whose bezier-x/-y go to the slur when its stop is matched to it (Folio) */
        pugi::xml_node m_node;
    };

    struct CloseSlur {
        CloseSlur(int measureCount, short int number, curvature_CURVEDIR curvedir, pugi::xml_node node)
        {
            m_measureCount = measureCount;
            m_number = number;
            m_curvedir = curvedir;
            m_node = node;
        }

        int m_measureCount;
        short int m_number;
        curvature_CURVEDIR m_curvedir;
        /* The <slur type="stop">, whose offsets go to the slur when a start is matched to it (Folio) */
        pugi::xml_node m_node;
    };

    struct OpenSpanner {
        OpenSpanner(const int &dirN, const int &lastMeasureCount)
        {
            m_dirN = dirN;
            m_lastMeasureCount = lastMeasureCount;
        }

        int m_dirN;
        int m_lastMeasureCount;
    };

    struct OpenArpeggio {
        OpenArpeggio(const int &arpegN, const Fraction &timeStamp)
        {
            m_arpegN = arpegN;
            m_timeStamp = timeStamp;
        }

        int m_arpegN;
        Fraction m_timeStamp;
    };

    struct EndingInfo {
        EndingInfo() {}

        EndingInfo(const std::string &number, const std::string &type, const std::string &text)
        {
            m_number = number;
            m_type = type;
            m_text = text;
        }

        std::string m_number;
        std::string m_type;
        std::string m_text;
    };

    struct RepeatInfo {
        RepeatInfo()
        {
            m_times = 1;
            m_afterJump = false;
        }

        RepeatInfo(int times, bool afterJump)
        {
            m_times = times;
            m_afterJump = afterJump;
        }

        int m_times;
        bool m_afterJump;
    };

    struct JumpInfo {
        typedef enum { NONE = 0, DALSEGNO, DACAPO, TOCODA } JUMPTYPE;

        JumpInfo() { m_jump = NONE; }
        JumpInfo(JUMPTYPE jump, const std::string &label, const std::list<int> &times)
        {
            m_label = label;
            m_jump = jump;
            m_times = times;
        }
        JumpInfo(JUMPTYPE jump, const std::list<int> &times)
        {
            m_jump = jump;
            m_times = times;
        }
        JumpInfo(JUMPTYPE jump) { m_jump = jump; }

        std::string m_label;
        JUMPTYPE m_jump;
        std::list<int> m_times;
    };

    struct FineInfo {
        FineInfo() { m_fine = false; }
        FineInfo(bool fine) { m_fine = fine; }

        bool m_fine;
    };

    struct SectionInfo {
        SectionInfo(bool repeatStart = false)
        {
            m_visited = 0;
            m_classId = SECTION;
            m_target = NULL;
            m_repeatStart = repeatStart;
        }
        SectionInfo(const EndingInfo &endingInfo)
        {
            m_visited = 0;
            m_classId = ENDING;
            m_target = NULL;
            m_endingInfo = endingInfo;
            m_repeatStart = false;
        }
        SectionInfo(const RepeatInfo &repeatInfo)
        {
            m_visited = 0;
            m_classId = SECTION;
            m_target = NULL;
            m_repeatInfo = repeatInfo;
            m_repeatStart = false;
        }

        void merge(const EndingInfo &endingInfo)
        {
            m_classId = ENDING;
            m_endingInfo = endingInfo;
        }

        ClassId m_classId;
        Object *m_target;
        std::string m_label;
        EndingInfo m_endingInfo;
        RepeatInfo m_repeatInfo;
        bool m_repeatStart;
        JumpInfo m_jumpInfo;
        FineInfo m_fineInfo;
        int m_visited;
    };

    struct ClefChange {
        ClefChange(int measureCount, Staff *staff, Layer *layer, Clef *clef, const int &scoreOnset, bool afterBarline)
        {
            m_measureCount = measureCount;
            m_staff = staff;
            m_layer = layer;
            m_clef = clef;
            m_scoreOnset = scoreOnset;
            m_afterBarline = afterBarline;
        }

        int m_measureCount;
        Staff *m_staff;
        Layer *m_layer;
        Clef *m_clef;
        int m_scoreOnset; // the score position of clef change
        bool m_afterBarline = false; // musicXML attribute
    };

    struct OpenDashes {
        OpenDashes(const int dirN, int staffNum, const int measureCount)
        {
            m_dirN = dirN;
            m_staffNum = staffNum;
            m_measureCount = measureCount;
        }

        int m_dirN; // direction number
        int m_staffNum;
        int m_measureCount; // measure number of dashes start
    };

    struct OpenTie {
        OpenTie(Tie *tie, Note *note, int layerNum)
        {
            m_tie = tie;
            m_note = note;
            m_layerNum = layerNum;
        }

        Tie *m_tie = NULL;
        Note *m_note = NULL;
        int m_layerNum = 0;
    };

    struct CloseTie {
        CloseTie(Note *note, int layerNum, pugi::xml_node node)
        {
            m_note = note;
            m_layerNum = layerNum;
            m_node = node;
        }

        Note *m_note = NULL;
        int m_layerNum = 0;
        /* The <tied type="stop">, whose offsets go to the tie when a start is matched to it (Folio) */
        pugi::xml_node m_node;
    };

    struct Accidental {
        Accidental()
        {
            m_accid = ACCIDENTAL_WRITTEN_NONE;
            m_glyphName = "";
            m_glyphAuth = "";
        }

        Accidental(data_ACCIDENTAL_WRITTEN accid, std::string glyphName, std::string glyphAuth)
        {
            m_accid = accid;
            m_glyphName = glyphName;
            m_glyphAuth = glyphAuth;
        }

        data_ACCIDENTAL_WRITTEN m_accid;
        std::string m_glyphName;
        std::string m_glyphAuth;
    };

    /*
     * Where a note, or an octave shift's start or stop, is in time in its part (Folio, markFixes): the count of its
     * measure (as m_measureCounts holds it) and its position there in quarter notes (the measure's time read so far,
     * over its <divisions>). A direction's <offset> is not added.
     */
    struct TimePosition {
        TimePosition(int measureCount, const Fraction &position)
        {
            m_measureCount = measureCount;
            m_position = position;
        }

        bool operator<(const TimePosition &other) const
        {
            if (m_measureCount != other.m_measureCount) return (m_measureCount < other.m_measureCount);
            return (m_position < other.m_position);
        }

        int m_measureCount;
        Fraction m_position;
    };

    /*
     * A note with a pitch, read with markFixes, that an octave shift may displace (Folio): the staff it is drawn on,
     * its part (by the part's staff offset), its voice (its layer's n and that layer's staff, which name one voice in
     * every measure, where each measure has layers of its own) and where it is in time. A chord's note is at its
     * chord's position; a grace note at the running position, with the note it precedes.
     */
    struct OctaveNote {
        OctaveNote(Note *note, int staffN, int partOffset, int layerN, int layerStaffN, const TimePosition &time)
            : m_time(time)
        {
            m_note = note;
            m_staffN = staffN;
            m_partOffset = partOffset;
            m_layerN = layerN;
            m_layerStaffN = layerStaffN;
        }

        Note *m_note;
        int m_staffN;
        int m_partOffset;
        int m_layerN;
        int m_layerStaffN;
        TimePosition m_time;
    };

    /*
     * An octave shift read with markFixes (Folio): its octave, the staff whose notes it displaces (as m_octDis indexes
     * it), its part (by the part's staff offset), its displacement (as m_octDis holds it), and where its start and,
     * once read, the stop that closes it are in time.
     */
    struct OctaveSpan {
        OctaveSpan(Octave *octave, int staffN, int partOffset, int dis, const TimePosition &start) : m_start(start)
        {
            m_octave = octave;
            m_staffN = staffN;
            m_partOffset = partOffset;
            m_dis = dis;
        }

        Octave *m_octave;
        int m_staffN;
        int m_partOffset;
        int m_dis;
        TimePosition m_start;
        std::optional<TimePosition> m_stop;
    };

    // Folio: the first part may have provided a common key before other parts were read.
    struct WrittenKeys {
        ScoreDef *m_scoreDef = NULL;
        std::map<int, pugi::xml_node> m_byStaff;
    };

    /* The distances a measure's <print> sets for the system that contains it, in tenths (Folio) */
    struct SystemLayout {
        /* <system-layout><system-distance>: from the previous system's bottom line to this system's top line */
        std::optional<double> m_systemDistance;
        /* <staff-layout><staff-distance>, by staff @n: from the bottom line of the staff above to its top line */
        std::map<int, double> m_staffDistances;
    };
} // namespace musicxml

#endif // NO_MUSICXML_SUPPORT

//----------------------------------------------------------------------------
// MusicXmlInput
//----------------------------------------------------------------------------

class MusicXmlInput : public Input {
public:
    // constructors and destructors
    MusicXmlInput(Doc *doc);
    virtual ~MusicXmlInput();

private:
    /*
     * Objects that were not successfully added and should be destroyed at the end of the import
     */
    ListOfObjects m_garbage;

#ifndef NO_MUSICXML_SUPPORT
public:
    bool Import(const std::string &musicxml) override;

    /*
     * @name Public methods for converting MusicXML values to MEI attributes.
     */
    ///@{
    static data_ACCIDENTAL_WRITTEN ConvertAccidentalToAccid(const std::string &value);
    ///@}

private:
    /*
     * Top level method called from ImportFile or Import
     */
    bool ReadMusicXml(pugi::xml_node root);

    /*
     * Method to fill MEI header with title
     */
    void ReadMusicXmlTitle(pugi::xml_node title);

    /*
     * @name Top level methods for reading MusicXML part and measure elements.
     */
    ///@{
    bool ReadMusicXmlPart(pugi::xml_node node, Section *section, short int nbStaves, const short int staffOffset);
    bool ReadMusicXmlMeasure(pugi::xml_node node, Section *section, Measure *measure, short int nbStaves,
        const short int staffOffset, int index);
    ///@}

    /*
     * Methods for reading the first MusicXML attributes element as MEI staffDef.
     * Returns the number of staves in the part.
     */
    short int ReadMusicXmlPartAttributesAsStaffDef(
        pugi::xml_node node, StaffGrp *staffGrp, const short int staffOffset);

    /*
     * @name Methods for reading the content of a MusicXML measure.
     */
    ///@{
    void ReadMusicXmlAttributes(pugi::xml_node, Section *section, Measure *measure);
    void ReadMusicXmlBackup(pugi::xml_node, Measure *measure, const std::string &measureNum);
    void ReadMusicXmlBarLine(pugi::xml_node, Measure *measure);
    void ReadMusicXmlDirection(
        pugi::xml_node, Measure *measure, const std::string &measureNum, const short int staffOffset, Section *section);
    void ReadMusicXmlFigures(pugi::xml_node, Measure *measure);
    void ReadMusicXmlForward(pugi::xml_node, Measure *measure, const std::string &measureNum);
    void ReadMusicXmlHarmony(pugi::xml_node, Measure *measure, const short int staffOffset);
    void ReadMusicXmlNote(pugi::xml_node, Measure *measure, const short int staffOffset, Section *section);
    void ReadMusicXmlPrint(pugi::xml_node, Section *section, Measure *measure);
    void ReadPartDisplay(pugi::xml_node node, Measure *measure, int staffN, bool group);
    void ReadMusicXmlPrintLayout(pugi::xml_node, int index, short int nbStaves, const short int staffOffset);
    void ReadMusicXmlSound(pugi::xml_node, Measure *measure, Section *section);
    bool ReadMusicXmlBeamsAndTuplets(const pugi::xml_node &node, Layer *layer, bool isChord);
    void ReadMusicXmlTupletStart(const pugi::xml_node &node, const pugi::xml_node &tupletStart, Layer *layer);
    void ReadMusicXmlBeamStart(const pugi::xml_node &node, const pugi::xml_node &beamStart, Layer *layer);
    void ReadMusicXMLMeterSig(const pugi::xml_node &node, Object *parent);
    void ReadMusicXmlTies(const pugi::xml_node &node, Layer *layer, Note *note, Measure *measure);
    ///@}

    /**
     * Process all clef change queue and add clefs to corresponding places in the score
     */
    void ProcessClefChangeQueue(Section *section);

    /**
     * @name Octave shifts by time (Folio, markFixes)
     * GetTimePosition: where the reading is in time in its part, in `measure` (see musicxml::TimePosition).
     * DisplaceOctavesByTime, once every part is read: each octave shift displaces the notes drawn on its staff, in its
     * part, at or after its start and before the stop that closed it (to the end of its part when none did). When
     * those notes lie in more than one voice, its line runs from the first of them in time to the last: its startid
     * becomes the first (of the notes at one position, the first read) and, when it has a stop, its endid the last
     * (of those, the last read). One over a single voice, or over no note, keeps the startid and endid read. A note in
     * the time of two octave shifts takes the displacement of the one that starts later (at one position, the one
     * read later).
     */
    ///@{
    musicxml::TimePosition GetTimePosition(Measure *measure) const;
    void DisplaceOctavesByTime();
    ///@}

    /**
     * Find the measure created for a given measure count (document position within the part).
     * Measure numbers are not unique, so control elements and clef changes resolve their
     * measure by count instead.
     */
    Measure *FindMeasureByCount(int measureCount) const;

    /**
     * @name System and staff distances (Folio)
     * <defaults> system-distance and staff-distance become score-wide values: scoreDef@spacing.system on the main
     * scoreDef, and @spacing on each part's staffDef with that staff number (the number defaults to 1). A <print>, in
     * any part, sets distances for the system that contains its measure only: InsertSystemLayouts puts them in a
     * scoreDef just before that measure, as @spacing.system and staffDef@spacing. The first value read wins (parts
     * are read in score order). A distance is never set on the first staff, which the system distance places.
     * Values are tenths in MusicXML and vu (tenths / 5) in MEI; one that is not a finite number of at least 0 is
     * ignored.
     */
    ///@{
    void ReadMusicXmlDefaultsLayout(pugi::xml_node root, ScoreDef *scoreDef);
    void SetDefaultStaffDistances(StaffGrp *staffGrp, const short int staffOffset);
    void InsertSystemLayouts(Section *section);
    static bool ReadDistance(pugi::xml_node node, double &tenths);
    ///@}

    /**
     * Add clef changes to all layers of a given measure, staff, and time stamp
     */
    void AddClefs(Measure *measure, const musicxml::ClefChange &clefChange);

    /**
     * Add clef as layer element to specified layer and #sameas clefs to previous layers, if needed
     */
    void InsertClefToLayer(Staff *staff, Layer *layer, Clef *clef, int scoreOnSet);

    /*
     * @name Helper function to insert clef into correct position in layer/other parent based on the insertAfter
     * variable.
     */
    ///@{
    void InsertClefIntoObject(Object *layerElement, Clef *clef, Layer *layer, int scoreOnset, bool insertAfter);
    void InsertClefIntoObject(Object *parent, Clef *clef, Object *relevantChild, bool insertAfter);
    ///@}

    /*
     * Add a Measure to the section.
     * If the measure already exists it will move all its content.
     * The measure can contain only staves. Other elements must be stacked on m_floatingElements.
     */
    void AddMeasure(Section *section, Measure *measure, int i);

    /*
     * Add a Layer element to the layer or to the LayerElement at the top of m_elementStack.
     */
    void AddLayerElement(Layer *layer, LayerElement *element, int duration = 0);

    /*
     * Add an accidental to a note.
     */
    void AddAccidental(pugi::xml_node accidental, Note *note);

    /*
     * Returns the appropriate layer for a node looking at its MusicXML staff and voice elements.
     */
    Layer *SelectLayer(pugi::xml_node node, Measure *measure);

    /*
     * Returns the appropriate first layer of a staff.
     */
    Layer *SelectLayer(short int staffNb, Measure *measure);

    /*
     * Returns the layer with \@n=layerNb on the staff.
     * Creates the layer if not found.
     */
    Layer *SelectLayer(short int layerNb, Staff *staff);

    /*
     * @name Methods for converting the content of MusicXML attributes.
     */
    ///@{
    Clef *ConvertClef(const pugi::xml_node &clef);
    KeySig *ConvertKey(const pugi::xml_node &key);
    static std::set<data_PITCHNAME> ConvertKeyAlteredPitches(const pugi::xml_node &key);
    ///@}

    /*
     * Remove the last ClassId element on top of m_elementStack.
     * For example, when closing a beam, we need to remove it from the stack, but it is not
     * necessary the top one (for example we can have an opened chord there).
     */
    void RemoveLastFromStack(ClassId classId, Layer *layer);

    /**
     * Check if element of classId type is present on the specified layer
     */
    bool IsInStack(ClassId classId, Layer *layer);

    /*
     * @name Helper methods for checking presence of values of attributes or elements
     */
    ///@{
    bool HasAttributeWithValue(const pugi::xml_node node, const std::string &attribute, const std::string &value) const;
    bool IsElement(const pugi::xml_node node, const std::string &name) const;
    bool HasContentWithValue(const pugi::xml_node node, const std::string &value) const;
    ///@}

    /*
     * @name Helper methods to work with sections and expansions.
     */
    ///@{
    bool MeasureInExistingSection(const Measure *measure) const;
    void CreateExpansion(Section *section);
    ///@}

    /*
     * @name Helper methods for retrieving attribute values or element content
     */
    ///@{
    std::string GetContent(const pugi::xml_node node) const;
    std::string GetContentOfChild(const pugi::xml_node node, const std::string &child) const;
    ///@}

    /*
     * @name Methods for opening and closing ties and slurs.
     * Opened ties and slurs are stacked together with musicxml::OpenTie
     * and musicxml::OpenSlur objects.
     * Slur starts and ends are matched based on its number.
     */
    ///@{
    void OpenTie(Note *note, Tie *tie, int layerNum);
    void CloseTie(Note *note, int layerNum, pugi::xml_node tieNode);
    void OpenSlur(Measure *measure, short int number, Slur *slur, curvature_CURVEDIR dir, pugi::xml_node slurNode);
    void CloseSlur(
        Measure *measure, short int number, LayerElement *element, curvature_CURVEDIR dir, pugi::xml_node slurNode);
    void CloseBeamSpan(Staff *staff, Layer *layer, LayerElement *element);
    void MatchTies(bool matchLayers);
    bool MatchTieNotes(const Note *start, const Note *end) const;
    ///@}

    /*
     * @name Helper methods for rendering text elements
     */
    ///@{
    std::string GetWordsOrDynamicsText(const pugi::xml_node node) const;
    void TextRendition(const pugi::xpath_node_set words, ControlElement *element) const;
    std::string StyleLabel(pugi::xml_node display);
    void PrintMetronome(pugi::xml_node metronome, Tempo *tempo);
    ///@}

    /*
     * @name Helper methods for filling in space elements
     */
    ///@{
    void FillSpace(Layer *layer, int dur, bool withClefs = false, int processed = 0);
    ///@}

    /*
     * @name Helper method for generating additional IDs
     */
    ///@{
    void GenerateID(pugi::xml_node node);
    ///@}

    /*
     * @name Helpers for giving an element the id of the MusicXML node(s) it was made from (Folio).
     * Of the nodes, in document order, the first whose id no element has taken yet gives it. If every id on the nodes
     * is taken, the element keeps its generated id, so two elements never share an id. A warning is logged, or only
     * an info message when the same node gave the id to another element (valid input: Verovio draws words in both a
     * dynam and a tempo).
     */
    ///@{
    void SetIDFromNode(Object *object, const pugi::xml_node node);
    void SetIDFromNodes(Object *object, pugi::xpath_node_set nodes);
    ///@}

    /**
     * Folio: gives `object` the id of the mark element `mark`, written in the <note> `note`: the mark's own id when it
     * has one (through SetIDFromNode, or plus `suffix` when one is given), else the derived id
     * "<note id>.<mark name>[.<n>]<suffix>" (README "Mark ids"). No id when neither has one, or when `mark` is not an
     * element. An id already given keeps the object's generated id, with a warning.
     */
    void SetMarkID(
        Object *object, const pugi::xml_node note, const pugi::xml_node mark, const std::string &suffix = "");

    /*
     * @name Helpers for drawing an element where MusicXML relative-x and relative-y put it (Folio).
     * The values are tenths and become MEI offsets in vu (tenths / 5); y is up in both. ReadTenths returns false and
     * leaves the value as it is when the node has no such attribute.
     * SetOffsetsFromNode(s): relative-x becomes ho and relative-y vo. Of the nodes, in document order, the first that
     * has the attribute gives it, so each attribute may come from a different node.
     * Slurs: the start's relative-x and relative-y become startho and startvo, the stop's endho and endvo.
     * Hairpins: the start wedge's relative-x becomes startho and its relative-y vo, which moves the whole hairpin; the
     * stop wedge's relative-x becomes endho, and its relative-y is not read.
     * SetSlurBezier: the start's bezier-x/-y (c1, relative to the start point) and the stop's (c2, relative to the end
     * point) become @bezier "c1x c1y c2x c2y" in vu, when at least one of the four is present; a missing one is 0.
     * Without any, the slur keeps Verovio's shape. bezier-x2/-y2 and bezier-offset are not read.
     */
    ///@{
    bool ReadTenths(const pugi::xml_node node, const char *attribute, data_MEASUREMENTSIGNED &value) const;
    void SetOffsetsFromNode(OffsetInterface *element, const pugi::xml_node node) const;
    void SetOffsetsFromNodes(OffsetInterface *element, pugi::xpath_node_set nodes) const;
    void SetSlurStartOffsets(Slur *slur, const pugi::xml_node node) const;
    void SetSlurEndOffsets(Slur *slur, const pugi::xml_node node) const;
    void SetSlurBezier(Slur *slur, const pugi::xml_node start, const pugi::xml_node stop) const;
    void SetHairpinStartOffsets(Hairpin *hairpin, const pugi::xml_node node) const;
    void SetHairpinEndOffsets(Hairpin *hairpin, const pugi::xml_node node) const;
    /** Folio: a level line's start. relative-x becomes startho and relative-y vo, as a hairpin's. */
    void SetLineStartOffsets(ControlElement *line, const pugi::xml_node node) const;
    /** Folio: a level line's stop. relative-x becomes the endho of the line it closes; relative-y is not read. */
    void SetLineEndOffsets(ControlElement *line, const pugi::xml_node node) const;
    /** Folio: a line free at both ends (glissando, slide, tie). The start's become startho and startvo. */
    void SetSpanStartOffsets(OffsetSpanningInterface *line, const pugi::xml_node node) const;
    /** Folio: the stop's become endho and endvo. */
    void SetSpanEndOffsets(OffsetSpanningInterface *line, const pugi::xml_node node) const;
    ///@}

    /*
     * @name Helper method for meterSigGrp. Separates beat/beat-type into MeterSig and adds them to the MeterSigGrp.
     * Returns total meterCount and meterUnit for the group
     */
    ///@{
    std::pair<std::vector<int>, int> GetMeterSigGrpValues(const pugi::xml_node &node, MeterSigGrp *parent);
    ///@}

    /*
     * @name Helper method for multirests. Returns number of measure hidden by MRest before
     * measure with certain index
     */
    ///@{
    int GetMrestMeasuresCountBeforeIndex(int index) const;
    int GetTstampMeasureOffset(int start, int end) const;
    ///@}

    /*
     * @name Helper method for multirests. Checks whether measure should be hidden as part of MRest
     */
    ///@{
    bool IsMultirestMeasure(int index) const;
    ///@}

    /*
     * @name Helper method for styling fermatas
     */
    ///@{
    void SetFermataExternalSymbols(Fermata *fermata, const std::string &shape);
    void ShapeFermata(Fermata *fermata, pugi::xml_node node);
    ///@}

    /*
     * @name Helper method for getting glyph numbers for ornaments based on approach/depart attributes
     */
    ///@{
    std::string GetOrnamentGlyphNumber(int attributes) const;
    ///@}

    /*
     * @name Helper method for setting \@staff attribute for chords
     */
    ///@{
    void SetChordStaff(Layer *layer);
    ///@}

    /*
     * @name Helper for a chord's stem length from MusicXML default-y (Folio), called when the chord is complete.
     * lastNote is the chord's last <note>; the chord's notes are it and the notes before it back to the first, which
     * has no <chord/>. When every note has default-y and is on the same staff, the chord's stem is up or down and a
     * note has <stem default-y>, the length is |stem default-y - tip default-y| / 5 vu, where the tip note is the
     * highest for stem up and the lowest for stem down: Verovio measures a chord's stem.len from its tip note.
     */
    ///@{
    void SetChordStemLen(Layer *layer, const pugi::xml_node lastNote);
    ///@}

    /**
     * @name Find or create a ScoreDef before the given measure
     */
    ///@{
    ScoreDef *GetOrCreateLastScoreDef(Section *section);
    void InsertWrittenKeys(Section *section, int staffCount);
    ///@}

    /*
     * @name Helper for detecting the slur curve direction
     */
    static curvature_CURVEDIR CombineCurvedir(curvature_CURVEDIR startDir, curvature_CURVEDIR stopDir);

    /*
     * @name Methods for converting MusicXML values to MEI attributes.
     */
    ///@{
    static data_ACCIDENTAL_GESTURAL ConvertAlterToAccid(const float value);
    static data_ARTICULATION ConvertArticulations(const std::string &value);
    static data_BARRENDITION ConvertStyleToRend(const std::string &value, const bool repeat);
    static data_BOOLEAN ConvertWordToBool(const std::string &value);
    static data_DURATION ConvertTypeToDur(const std::string &value);
    static data_HEADSHAPE ConvertNotehead(const std::string &value);
    static data_LINESTARTENDSYMBOL ConvertLineEndSymbol(const std::string &value);
    static data_MIDIVALUE ConvertDynamicsToMidiVal(const float dynamics);
    static data_PITCHNAME ConvertStepToPitchName(const std::string &value);
    static data_TEXTRENDITION ConvertEnclosure(const std::string &value);
    static beamRend_FORM ConvertBeamFanToForm(const std::string &value);
    static curvature_CURVEDIR InferCurvedir(const pugi::xml_node slurOrTie);
    static fermataVis_SHAPE ConvertFermataShape(const std::string &value);
    static pedalLog_DIR ConvertPedalTypeToDir(const std::string &value);
    static repeatMarkLog_FUNC ConvertJumpType(const std::string &value);
    static sylLog_CON ConvertElisionToCon(const pugi::xml_node elision);
    static tupletVis_NUMFORMAT ConvertTupletNumberValue(const std::string &value);
    static std::u32string ConvertTypeToVerovioText(const std::string &value);
    static std::string ConvertAlterToSymbol(const std::string &value, bool plusMinus = false);
    static std::string ConvertKindToSymbol(const std::string &value);
    static std::string ConvertKindToText(const std::string &value);
    static std::string ConvertDegreeToText(const pugi::xml_node harmony, bool skipHidden);
    static std::string ConvertFigureGlyph(const std::string &value);
    ///@}

    /*
     * @name Methods for converting between MusicXML <pitch> and MIDI note numbers.
     */
    ///@{
    static int PitchToMidi(const std::string &step, int alter, int octave);
    static void MidiToPitch(int midi, std::string &step, int &alter, int &octave);
    ///@}

    /*
     * @name Helper to create a string from pitch/alter values.
     */
    static std::string PitchAlterToString(data_PITCHNAME pname, float alter);

public:
    //
private:
    /* octave offset */
    std::vector<int> m_octDis;
    /* With markFixes, the notes with a pitch and the octave shifts read, in reading order, for DisplaceOctavesByTime
     * (Folio) */
    std::vector<musicxml::OctaveNote> m_octaveNotes;
    std::vector<musicxml::OctaveSpan> m_octaveSpans;
    /* measure repeats */
    bool m_mRpt = false;
    /* measure repeats */
    bool m_slash = false;
    /* MIDI ticks */
    int m_ppq = -1;
    /* measure time */
    int m_durTotal = 0;
    /* measure time */
    int m_durFb = 0;
    /* meter signature */
    std::vector<int> m_meterCount = { 4 };
    int m_meterUnit = 4;
    MeterCountSign m_meterSign = MeterCountSign::None;
    /* part information */
    Label *m_label = NULL;
    LabelAbbr *m_labelAbbr = NULL;
    InstrDef *m_instrdef = NULL;
    /* MIDI keys of unpitched notes per part and instrument id ("" for a part with a single instrument) */
    std::map<std::string, std::map<std::string, int>> m_unpitchedKeys;
    /* LastElementID */
    std::string m_ID;
    /* A map of stacks for piling open LayerElements (beams, tuplets, chords, btrem, ftrem) separately per layer */
    std::map<Layer *, std::vector<LayerElement *>> m_elementStackMap;
    /* A maps of time stamps (score time) to indicate write pointer of a given layer */
    std::map<Layer *, int> m_layerEndTimes;
    std::map<Layer *, std::multimap<int, LayerElement *>> m_layerTimes;
    /* Verse numbers with a pending <extend type="stop"/> per staff/layer @n, to anchor on the following note */
    std::map<std::pair<int, int>, std::set<int>> m_pendingExtenderStops;
    /* To remember layer of last element (note) to handle chords */
    Layer *m_prevLayer = NULL;
    /* To remember current layer to properly handle layers/staves/cross-staff elements */
    Layer *m_currentLayer = NULL;
    bool m_isLayerInitialized = false;
    /* The stack for open slurs */
    std::vector<std::pair<Slur *, musicxml::OpenSlur>> m_slurStack;
    /* The stack for slur stops that might come before the slur has been opened */
    std::vector<std::pair<LayerElement *, musicxml::CloseSlur>> m_slurStopStack;
    /* The stack for open ties */
    std::vector<musicxml::OpenTie> m_tieStack;
    /* The stack for tie stops that might come before that tie was opened */
    std::vector<musicxml::CloseTie> m_tieStopStack;
    /* The stack for hairpins */
    std::vector<std::pair<Hairpin *, musicxml::OpenSpanner>> m_hairpinStack;
    /* The stack for hairpin stops that might occur before a hairpin was started staffNumber, tStamp2, (hairpinNumber,
     * measureCount), and the stop <wedge>, whose offsets go to the hairpin when a start is matched to it (Folio) */
    std::vector<std::tuple<int, double, musicxml::OpenSpanner, pugi::xml_node>> m_hairpinStopStack;
    /* The stack for the beamspans with numbers of staff/layer where starting element is located*/
    std::vector<std::pair<BeamSpan *, std::pair<int, int>>> m_beamspanStack;
    std::vector<std::pair<BracketSpan *, musicxml::OpenSpanner>> m_bracketStack;
    std::vector<std::pair<Trill *, musicxml::OpenSpanner>> m_trillStack;
    /* Current section/ending info for start/stop */
    std::optional<musicxml::SectionInfo> m_sectionStart;
    std::optional<musicxml::SectionInfo> m_sectionStop;
    std::optional<musicxml::JumpInfo> m_jumpInfo;
    std::optional<musicxml::FineInfo> m_fineInfo;
    /* The list of sections/endings to be inserted at the end of XML import */
    std::vector<std::pair<musicxml::SectionInfo, std::vector<Measure *>>> m_sections;
    /* The stack of open dashes (direction-type) containing *ControlElement, OpenDashes */
    std::vector<std::pair<ControlElement *, musicxml::OpenDashes>> m_openDashesStack;
    /* The stacks for ControlElements */
    std::vector<Dir *> m_dirStack;
    std::vector<Dynam *> m_dynamStack;
    std::vector<Gliss *> m_glissStack;
    std::vector<Harm *> m_harmStack;

    // Folio (markFixes): start figure and measure, indexed by its note's staff, voice and the figure's row.
    std::map<std::tuple<int, std::string, int>, std::pair<F *, int>> m_openFigures;
    std::vector<Octave *> m_octaveStack;
    std::vector<Pedal *> m_pedalStack;
    std::vector<Tempo *> m_tempoStack;
    /*
     * The stack of floating elements (tie, slur, etc.) to be added at the
     * end of each measure, keyed by the measure count (document position)
     */
    std::vector<std::pair<int, ControlElement *>> m_controlElements;
    /* stack of clef changes to be inserted to all layers of a given staff */
    std::deque<musicxml::ClefChange> m_clefChangeQueue;
    /* stack of new arpeggios that get more notes added. */
    std::vector<std::pair<Arpeg *, musicxml::OpenArpeggio>> m_ArpeggioStack;
    /* a map for the measure counts storing the index of each measure created */
    std::map<Measure *, int> m_measureCounts;
    // The canonical measure of each source ordinal and the current part's most recent staff definition.
    std::vector<Measure *> m_sourceMeasures;
    StaffDef *m_noteStaffDef = NULL;
    /* Key changes after the initial staff definitions, by measure position and staff number (Folio). */
    std::map<int, musicxml::WrittenKeys> m_writtenKeys;
    /* measure rests */
    std::map<int, int> m_multiRests;
    /* a map of pitch/alter values to their corresponding accidental(s) */
    std::map<std::string, std::vector<musicxml::Accidental>> m_alterAccids;
    /* the pitches altered by the current key signature, by staff number */
    std::map<int, std::set<data_PITCHNAME>> m_keyAlteredPitches;
    /* A flag indicating we had a clef change */
    int m_clefChanged = 0;
    /* The ids given to elements by SetIDFromNode(s), each with the node that gave it, so that no id is given twice
     * (Folio) */
    std::map<std::string, pugi::xml_node> m_assignedIDs;
    /* The distances set by <print>, by measure count (Folio) */
    std::map<int, musicxml::SystemLayout> m_systemLayouts;
    /* The staff distances set by <defaults>, by staff number within a part, in tenths (Folio) */
    std::map<int, double> m_defaultStaffDistances;

#endif // NO_MUSICXML_SUPPORT
};

} // namespace vrv

#endif // __VRV_IOMUSXML_H__
