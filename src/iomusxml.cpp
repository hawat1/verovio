/////////////////////////////////////////////////////////////////////////////
// Name:        iomusxml.cpp
// Author:      Laurent Pugin and Klaus Rettinghaus
// Created:     22/09/2015
// Copyright (c) Authors and others. All rights reserved.
// Modified for Folio, 2026-12-19: center unpitched hits on a single line.
// Modified for Folio, 2026-12-19: pair text and dynamic extenders on the correct part and staff.
// Modified for Folio, 2026-12-19: count a collapsed rest once in the measure offset of a timestamp.
// Modified for Folio, 2026-12-19: read independent primary beam endpoints from MusicXML.
// Modified for Folio, 2026-12-19: distinguish after-graces from pickups in the same voice.
// Modified for Folio, 2026-12-19: read simultaneous nested tuplets with separate ratios and ends.
// Modified for Folio, 2026-12-18: follow changes to MusicXML instrument names at system starts.
// Modified for Folio, 2026-12-18: place a mid-bar piano clef at its MusicXML onset across held notes.
// Modified for Folio, 2026-12-18: skip empty notation queries and repeated part and measure searches.
// Modified for Folio, 2026-12-18: retain the number of MusicXML bars in a multi-measure rest.
// Modified for Folio, 2026-12-18: resolve extra notehead shapes and named glyphs.
// Modified for Folio, 2026-12-18: read multi-staff part symbols independently of enclosing brackets.
// Modified for Folio, 2026-12-18: with markFixes, match figured-bass extenders to their stops.
// Modified for Folio, 2026-12: keep the ids of direction children (words, dynamics, rehearsal, metronome, wedge).
// Modified for Folio, 2026-12: multimetric input fails the import (LogError, return false) instead of exit(1).
// Modified for Folio, 2026-12: read relative-x/relative-y as MEI offsets (directions, hairpins, slurs, notes).
// Modified for Folio, 2026-12: the vgrp key of dir, dynam, hairpin and pedal comes from default-y alone.
// Modified for Folio, 2026-12: words drawn in both a dynam and a tempo keep their id on one, logged as info.
// Modified for Folio, 2026-12: a chord's stem length comes from its notes' default-y and its <stem default-y>.
// Modified for Folio, 2026-12: <measure width> (tenths) becomes measure@width (vu), from the first part that has one.
// Modified for Folio, 2026-12: a beamed chord gets no stem length (the beam sets its stems).
// Modified for Folio, 2026-12: the start and stop slurs' bezier-x/-y (tenths) become slur@bezier (vu).
// Modified for Folio, 2026-12: system and staff distances from <defaults> and from <print> in every part (vu).
// Modified for Folio, 2026-12: <print> breaks come from the first part read; new-system="no" keeps the measure.
// Modified for Folio, 2026-12: credit-words keep their id and font-size (points) and break into lines; footer is first.
// Modified for Folio, 2026-12: articulations, technical marks and fingerings keep their id or take a derived one.
// Modified for Folio, 2026-12: ornaments, breath marks, caesuras and tremolos keep their id or take a derived one.
// Modified for Folio, 2026-12: arpeggios, tuplets and lyrics (on the verse) keep their id or take a derived one.
// Modified for Folio, 2026-12: harmony, figured bass, octave-shift, pedal, bracket and principal-voice keep their id.
// Modified for Folio, 2026-12: with markFixes, breath-mark and caesura values set the glyph.num they are drawn with.
// Modified for Folio, 2026-12: with markFixes, <stress> and <unstress> become artics (upstream drops them).
// Modified for Folio, 2026-12: with markFixes, every <fermata> of a note's <notations> makes a fermata (upstream: one).
// Modified for Folio, 2026-12: with markFixes, a mordent takes the accidental marks after it inside <ornaments>.
// Modified for Folio, 2026-12: with markFixes, a <notations> accidental-mark beside a mordent is not a note accidental.
// Modified for Folio, 2026-12: with markFixes, a <delayed-inverted-turn> takes the lower (inverted) form.
// Modified for Folio, 2026-12: with markFixes, a pedal with line="yes" and sign="yes" draws Ped. and its line.
// Modified for Folio, 2026-12: with markFixes, a pedal is read from any of its direction's direction-types.
// Modified for Folio, 2026-12: with markFixes, a harmony with <staff> keeps that staff, and hidden degrees add no text.
// Modified for Folio, 2026-12: with markFixes, a string number with no fret, on a staff not tablature, draws circled.
// Modified for Folio, 2026-12: read relative-x/relative-y on marks drawn at a point (arpeggios only with markFixes,
//   non-arpeggio brackets not at all).
// Modified for Folio, 2026-12: read relative-y, not relative-x, on a line start (octave shift, bracket, principal
//   voice, line pedal, glissando, slide, and a wavy line with no trill mark).
// Modified for Folio, 2026-12: SetLineStartOffsets, SetLineEndOffsets, SetSpanStartOffsets and SetSpanEndOffsets, the
//   helpers that give a line its start and end offsets.
// Modified for Folio, 2026-12: an octave shift, bracket and principal voice read relative-x on both ends: a start's is
//   the line's startho, a stop's the endho of every line it closes.
// Modified for Folio, 2026-12: a stop that closes a word's dashes gives its relative-x to the dir or dynam (endho); a
//   principal-voice stop with no open line is dropped.
// Modified for Folio, 2026-12: a trill mark's relative-x is read beside its line too; a wavy line's start and stop give
//   their relative-x to the line's start and end (startho, endho).
// Modified for Folio, 2026-12: a glissando's or slide's start and stop give their relative-x/relative-y to that end
//   alone (startho/startvo, endho/endvo).
// Modified for Folio, 2026-12: a tie's start and stop give their relative-x/relative-y to that end (startho/startvo,
//   endho/endvo), a deferred stop through its kept node; a let-ring tie reads none.
// Modified for Folio, 2026-12: a line pedal's start reads relative-x as startho; a stop's or change's, as its own ho.
// Modified for Folio, 2026-12: with markFixes, a bracket and a principal-voice line take their direction's placement
//   (place), and a bracket with no line-type is solid (lform), MusicXML's default.
// Modified for Folio, 2026-12: with markFixes, an octave shift displaces the notes of its staff in its time, in any
//   voice, not by document order, and over two or more voices its line runs from the first of them to the last
//   (DisplaceOctavesByTime).
// Modified for Folio, 2026-12: keep differing written key changes by staff, including multi-staff parts.
// Modified for Folio, 2026-12: give each staff one multi-rest, even when the measure has no backup.
/////////////////////////////////////////////////////////////////////////////

#include "iomusxml.h"

//----------------------------------------------------------------------------

#include <cassert>
#include <climits>
#include <cmath>
#include <numeric>
#include <regex>
#include <sstream>

//----------------------------------------------------------------------------

#include "arpeg.h"
#include "beam.h"
#include "beamspan.h"
#include "beatrpt.h"
#include "bracketspan.h"
#include "breath.h"
#include "btrem.h"
#include "caesura.h"
#include "chord.h"
#include "clef.h"
#include "comparison.h"
#include "course.h"
#include "customtuning.h"
#include "dir.h"
#include "doc.h"
#include "dynam.h"
#include "ending.h"
#include "f.h"
#include "fb.h"
#include "fermata.h"
#include "fing.h"
#include "ftrem.h"
#include "gliss.h"
#include "gracegrp.h"
#include "grpsym.h"
#include "hairpin.h"
#include "harm.h"
#include "instrdef.h"
#include "keyaccid.h"
#include "label.h"
#include "labelabbr.h"
#include "layer.h"
#include "lb.h"
#include "lv.h"
#include "mdiv.h"
#include "measure.h"
#include "metersiggrp.h"
#include "mnum.h"
#include "mordent.h"
#include "mrest.h"
#include "mrpt.h"
#include "mspace.h"
#include "multirest.h"
#include "note.h"
#include "octave.h"
#include "offsetinterface.h"
#include "pb.h"
#include "pedal.h"
#include "pgfoot.h"
#include "pghead.h"
#include "reh.h"
#include "rend.h"
#include "repeatmark.h"
#include "rest.h"
#include "sb.h"
#include "score.h"
#include "section.h"
#include "slur.h"
#include "smufl.h"
#include "space.h"
#include "staff.h"
#include "staffdef.h"
#include "staffgrp.h"
#include "syl.h"
#include "tabdursym.h"
#include "tabgrp.h"
#include "tempo.h"
#include "text.h"
#include "tie.h"
#include "trill.h"
#include "tuning.h"
#include "tuplet.h"
#include "turn.h"
#include "verse.h"
#include "vrv.h"

namespace vrv {

// Using flags mordent can be easily visualized with the value. E.g.
// 0x212 - approach and depart are both below and form is normal
// APPR_Below | FORM_Normal | DEP_Below
enum MordentExtSymbolFlags {
    APPR_Above = 0x100,
    APPR_Below = 0x200,
    FORM_Normal = 0x10,
    FORM_Inverted = 0x20,
    DEP_Above = 0x1,
    DEP_Below = 0x2
};

enum class MetronomeElements { BEAT_UNIT, BEAT_UNIT_DOT, PER_MINUTE, SEPARATOR };

//----------------------------------------------------------------------------
// MusicXmlInput
//----------------------------------------------------------------------------

MusicXmlInput::MusicXmlInput(Doc *doc) : Input(doc) {}

MusicXmlInput::~MusicXmlInput()
{
    // Clean the collected garbage
    for (Object *object : m_garbage) {
        delete object;
    }
}

#ifndef NO_MUSICXML_SUPPORT

bool MusicXmlInput::Import(const std::string &musicxml)
{
    try {
        m_doc->Reset();
        m_doc->SetType(Raw);
        pugi::xml_document xmlDoc;
        xmlDoc.load_string(musicxml.c_str());
        pugi::xml_node root = xmlDoc.first_child();
        return ReadMusicXml(root);
    }
    catch (char *str) {
        LogError("%s", str);
        return false;
    }
}

//////////////////////////////////////////////////////////////////////////////
// XML helpers

bool MusicXmlInput::HasAttributeWithValue(
    const pugi::xml_node node, const std::string &attribute, const std::string &value) const
{
    assert(node);

    if (node.attribute(attribute.c_str()).value() == value) {
        return true;
    }
    return false;
}

bool MusicXmlInput::IsElement(const pugi::xml_node node, const std::string &name) const
{
    assert(node);

    if (std::string(node.name()) == name) {
        return true;
    }
    return false;
}

bool MusicXmlInput::HasContentWithValue(const pugi::xml_node node, const std::string &value) const
{
    assert(node);

    if (GetContent(node) == value) {
        return true;
    }
    return false;
}

std::string MusicXmlInput::GetContent(const pugi::xml_node node) const
{
    assert(node);

    if (node.text()) {
        return std::string(node.text().as_string());
    }
    return "";
}

std::string MusicXmlInput::GetContentOfChild(const pugi::xml_node node, const std::string &child) const
{
    pugi::xpath_node childNode = node.select_node(child.c_str());
    if (childNode.node()) {
        return GetContent(childNode.node());
    }
    return "";
}

Measure *MusicXmlInput::FindMeasureByCount(int measureCount) const
{
    auto measureIter = std::find_if(m_measureCounts.begin(), m_measureCounts.end(),
        [measureCount](const std::pair<Measure *, int> &elem) { return elem.second == measureCount; });
    return (measureIter != m_measureCounts.end()) ? measureIter->first : NULL;
}

musicxml::TimePosition MusicXmlInput::GetTimePosition(Measure *measure) const
{
    // Folio: the measure time read so far, in quarter notes; divisions not read yet (m_ppq < 1) count as 1
    return musicxml::TimePosition(m_measureCounts.at(measure), Fraction(m_durTotal, std::max(m_ppq, 1)));
}

void MusicXmlInput::DisplaceOctavesByTime()
{
    // Folio: for each note, the octave shift that displaces it: of those whose time holds it, the latest to start (in
    // reading order, so at one position the one read later)
    std::vector<const musicxml::OctaveSpan *> displacing(m_octaveNotes.size(), NULL);
    for (const musicxml::OctaveSpan &span : m_octaveSpans) {
        // The first of its notes in time (at one position, the first read), the last (the last read), and whether they
        // lie in more than one voice, each compared with the first found
        const musicxml::OctaveNote *first = NULL;
        const musicxml::OctaveNote *last = NULL;
        const musicxml::OctaveNote *found = NULL;
        bool voices = false;
        for (int i = 0; i < (int)m_octaveNotes.size(); ++i) {
            const musicxml::OctaveNote &octaveNote = m_octaveNotes.at(i);
            // The part is compared as well as the staff for a direction with no <staff>, which upstream reads as staff
            // 1 in any part: in a later part, it finds no note, and displaces none, as without markFixes
            if ((octaveNote.m_partOffset != span.m_partOffset) || (octaveNote.m_staffN != span.m_staffN)) continue;
            if (octaveNote.m_time < span.m_start) continue;
            if (span.m_stop && !(octaveNote.m_time < *span.m_stop)) continue;
            if (!found) found = &octaveNote;
            if ((octaveNote.m_layerN != found->m_layerN) || (octaveNote.m_layerStaffN != found->m_layerStaffN)) {
                voices = true;
            }
            if (!first || (octaveNote.m_time < first->m_time)) first = &octaveNote;
            if (!last || !(octaveNote.m_time < last->m_time)) last = &octaveNote;
            if (!displacing.at(i) || !(span.m_start < displacing.at(i)->m_start)) displacing.at(i) = &span;
        }
        // Folio: the startid and endid read are replaced only when the line's notes lie in more than one voice (layer
        // n and that layer's staff, in any measure): then startid is the first note in time and endid the last. A line
        // over one voice keeps the ids read, which may be a rest, an mRest, a space or a chord, as without markFixes.
        // Displacement is by time either way.
        if (!first || !voices) continue;
        span.m_octave->SetStartid("#" + first->m_note->GetID());
        // One with no stop keeps no endid, as without markFixes
        if (span.m_stop) span.m_octave->SetEndid("#" + last->m_note->GetID());
    }
    // Each note is displaced as m_octDis displaces it in document order: written octave and sounding octave (an octave
    // shift whose size gives no displacement, such as size="1", leaves its notes as they are read)
    for (int i = 0; i < (int)m_octaveNotes.size(); ++i) {
        if (!displacing.at(i) || (displacing.at(i)->m_dis == 0)) continue;
        Note *note = m_octaveNotes.at(i).m_note;
        const int octaveNum = note->GetOct();
        note->SetOct(octaveNum - displacing.at(i)->m_dis);
        note->SetOctGes(octaveNum);
    }
}

void MusicXmlInput::ProcessClefChangeQueue(Section *section)
{
    while (!m_clefChangeQueue.empty()) {
        musicxml::ClefChange clefChange = m_clefChangeQueue.front();
        m_clefChangeQueue.pop_front();
        Measure *currentMeasure = this->FindMeasureByCount(clefChange.m_measureCount);
        if (!currentMeasure) {
            LogWarning("MusicXML import: Clef change at measure %d, staff %d, time %d not inserted",
                clefChange.m_measureCount + 1, clefChange.m_staff->GetN(), clefChange.m_scoreOnset);
            delete clefChange.m_clef;
            continue;
        }
        if (!clefChange.m_scoreOnset && !clefChange.m_afterBarline) {
            Measure *previousMeasure = NULL;
            // First try to check whether current measure already exists in the section. Since *measure might
            // not match with the one in the section, comparison search should be done
            previousMeasure = vrv_cast<Measure *>(section->GetPrevious(currentMeasure, MEASURE));
            if (!previousMeasure) {
                this->AddClefs(currentMeasure, clefChange);
                continue;
            }
            AttNIntegerComparison comparisonStaff(STAFF, clefChange.m_staff->GetN());
            Staff *previousStaff = vrv_cast<Staff *>(previousMeasure->FindDescendantByComparison(&comparisonStaff));
            if (previousStaff == NULL) {
                this->AddClefs(currentMeasure, clefChange);
                continue;
            }
            Layer *previousLayer
                = vrv_cast<Layer *>(previousStaff->FindDescendantByType(LAYER, UNLIMITED_DEPTH, BACKWARD));
            if (previousLayer == NULL) {
                this->AddClefs(currentMeasure, clefChange);
            }
            else {
                // For previous measure we need to make sure that clef is set at the end, so pass high duration value
                // (since it won't matter there) and set measureCount to -1, since it doesn't matter as well
                int steps = 1;
                for (int &num : m_meterCount) steps += num;
                const int endDuration = 4 * m_ppq * steps / m_meterUnit;
                musicxml::ClefChange previousClefChange(
                    -1, previousStaff, previousLayer, clefChange.m_clef, endDuration, false);
                this->AddClefs(previousMeasure, previousClefChange);
            }
        }
        else {
            this->AddClefs(currentMeasure, clefChange);
        }
    }
}

void MusicXmlInput::AddClefs(Measure *measure, const musicxml::ClefChange &clefChange)
{
    // For both measure and staff make sure that corresponding staff/layer is actually a child of it
    int idx = measure->GetChildIndex(clefChange.m_staff);
    if (idx != -1) {
        idx = clefChange.m_staff->GetChildIndex(clefChange.m_layer);
        if (!clefChange.m_layer) {
            Layer *firstLayer = vrv_cast<Layer *>(clefChange.m_staff->GetChild(0, LAYER));
            if (firstLayer) {
                this->InsertClefToLayer(clefChange.m_staff, firstLayer, clefChange.m_clef, clefChange.m_scoreOnset);
            }
        }
        else if (idx != -1) {
            this->InsertClefToLayer(clefChange.m_staff, clefChange.m_layer, clefChange.m_clef, clefChange.m_scoreOnset);
        }
        else {
            // If staff doesn't have fitting layer for the clef but has layer with mSpace - this should be a case with
            // cross-staff clef. Remove mSpace in this case and add clef to it instead, filling space if required
            Object *mSpace = clefChange.m_staff->FindDescendantByType(MSPACE);
            if (mSpace) {
                Layer *parentLayer = dynamic_cast<Layer *>(mSpace->GetParent());
                if (mSpace && parentLayer) {
                    parentLayer->DeleteChild(mSpace);
                    m_elementStackMap[parentLayer] = {};
                    this->FillSpace(parentLayer, clefChange.m_scoreOnset);
                    parentLayer->AddChild(clefChange.m_clef);
                }
            }
            else {
                Layer *firstLayer = vrv_cast<Layer *>(clefChange.m_staff->GetChild(0, LAYER));
                if (firstLayer) {
                    this->InsertClefToLayer(clefChange.m_staff, firstLayer, clefChange.m_clef, clefChange.m_scoreOnset);
                }
            }
        }
    }
}

void MusicXmlInput::InsertClefToLayer(Staff *staff, Layer *layer, Clef *clef, int scoreOnset)
{
    // Since AddClef handles #sameas clef only for the future layers, we need to check any previous existing layers for
    // the same staff to see if we need to insert #sameas clef to them.
    ListOfObjects staffLayers = staff->FindAllDescendantsByType(LAYER, false);
    for (const auto &listLayer : staffLayers) {
        Layer *otherLayer = vrv_cast<Layer *>(listLayer);
        if (m_layerTimes.find(otherLayer) == m_layerTimes.end()) continue;
        // Get first element for the same (or higher if same is not present) duration
        const auto &start = m_layerTimes.at(otherLayer).lower_bound(scoreOnset);
        // Add either clef or #sameas, depending on the layer we're adding to
        Clef *clefToAdd = NULL;
        if (listLayer == layer) {
            clefToAdd = clef;
        }
        else {
            clefToAdd = new Clef();
            clefToAdd->SetSameas("#" + clef->GetID());
            clefToAdd->SetChangeTime(clef->GetChangeTime());
        }

        // In case scoreOnset is 0 - add clef before the first element
        if (!scoreOnset) {
            this->InsertClefIntoObject(start->second, clefToAdd, otherLayer, scoreOnset, false);
        }
        else {
            // If corresponding time couldn't be found (i.e. it's higher than any other duration in the layer) - add
            // clef to the end of the layer
            if (start == m_layerTimes.at(otherLayer).end()) {
                otherLayer->AddChild(clefToAdd);
                m_layerTimes.at(otherLayer).emplace(std::prev(m_layerTimes.at(otherLayer).end())->first, clefToAdd);
            }
            else {
                // Always try to add clefs at the end of current duration, to honor their order in the musicxml
                const int actualScoreOnSet = start->first;
                auto end = m_layerTimes.at(otherLayer).upper_bound(actualScoreOnSet);
                LayerElement *layerElement = (--end)->second;
                this->InsertClefIntoObject(layerElement, clefToAdd, otherLayer, actualScoreOnSet, true);
            }
        }
    }
}

void MusicXmlInput::InsertClefIntoObject(
    Object *layerElement, Clef *clef, Layer *layer, int scoreOnset, bool insertAfter)
{
    if (layerElement->GetParent()->Is(LAYER)) {
        this->InsertClefIntoObject(layer, clef, layerElement, insertAfter);
    }
    else {
        Object *parent = layerElement->GetParent();
        if (parent->IsAnyOf(std::array{ CHORD, FTREM, TABGRP })) {
            this->InsertClefIntoObject(parent->GetParent(), clef, parent, insertAfter);
        }
        else {
            this->InsertClefIntoObject(parent, clef, layerElement, insertAfter);
        }
    }
    if (insertAfter) m_layerTimes.at(layer).emplace(scoreOnset, clef);
}

void MusicXmlInput::InsertClefIntoObject(Object *parent, Clef *clef, Object *layerElement, bool insertAfter)
{
    if (parent->GetChildIndex(layerElement) == -1) return;
    if (insertAfter) {
        parent->InsertAfter(layerElement, clef);
    }
    else {
        parent->InsertBefore(layerElement, clef);
    }
}

void MusicXmlInput::AddMeasure(Section *section, Measure *measure, int i)
{
    assert(section);
    assert(i >= 0);

    Measure *contentMeasure = NULL;

    // we just need to add a measure
    if (section->GetChildCount(MEASURE) <= i - GetMrestMeasuresCountBeforeIndex(i)) {
        section->AddChild(measure);
        contentMeasure = measure;
        if (m_sourceMeasures.size() <= size_t(i)) m_sourceMeasures.resize(i + 1);
        m_sourceMeasures[i] = measure;
    }
    // otherwise copy the content to the corresponding existing measure
    else {
        // Most parts agree by both source ordinal and printed number. Retain the original
        // number search for irregular parts, including missing or repeated bar numbers.
        Measure *existingMeasure = (size_t(i) < m_sourceMeasures.size()) ? m_sourceMeasures[i] : NULL;
        if (!existingMeasure || existingMeasure->GetParent() != section || existingMeasure->GetN() != measure->GetN()) {
            existingMeasure = NULL;
            ListOfObjects matchingMeasures;
            AttNNumberLikeComparison comparisonMeasure(MEASURE, measure->GetN());
            section->FindAllDescendantsByComparison(&matchingMeasures, &comparisonMeasure, 1);
            for (Object *object : matchingMeasures) {
                Measure *matching = vrv_cast<Measure *>(object);
                if (!existingMeasure) existingMeasure = matching;
                if (m_measureCounts.at(matching) == i) {
                    existingMeasure = matching;
                    break;
                }
            }
        }
        if (existingMeasure) {
            for (auto current : measure->GetChildren()) {
                if (!current->Is(STAFF)) {
                    continue;
                }
                current->MoveItselfTo(existingMeasure);
            }
            for (const auto &display : measure->GetPartDisplays()) existingMeasure->AddPartDisplay(display);
            measure->ClearRelinquishedChildren();
            // The width comes from the first part that has one; a part without a width does not remove it
            if (!existingMeasure->HasWidth() && measure->HasWidth()) {
                existingMeasure->SetWidth(measure->AttWidth::GetWidth());
            }
        }
        else {
            // The measure was not transferred and not added to the tree. Its entire content will be deleted at the end.
            LogError("MusicXML import: Mismatching measure number %s", measure->GetN().c_str());
        }
        contentMeasure = existingMeasure;

        m_measureCounts.erase(measure);
        m_garbage.push_back(measure);
    }

    // Insert the measure in the section/ending structure that will be expanded at the end.
    if (contentMeasure && !MeasureInExistingSection(contentMeasure)) {
        // starting a new section
        if (m_sectionStart) {
            m_sections.push_back({ *m_sectionStart, {} });
        }
        // add current measure to current section
        if (!m_sections.empty()) {
            m_sections.back().second.push_back(contentMeasure);
        }
        // jump and fine info
        if (m_jumpInfo && !m_sections.empty()) {
            m_sections.back().first.m_jumpInfo = *m_jumpInfo;
        }
        if (m_fineInfo && !m_sections.empty()) {
            m_sections.back().first.m_fineInfo = *m_fineInfo;
        }
        // closing a section: open a new one
        if (m_sectionStop && !m_sections.empty()) {
            if (m_sectionStop->m_classId == ENDING) {
                m_sections.back().first.m_endingInfo = m_sectionStop->m_endingInfo;
            }
            else {
                m_sections.back().first.m_repeatInfo = m_sectionStop->m_repeatInfo;
            }
            m_sections.push_back({ musicxml::SectionInfo(), {} });
        }
    }
    m_sectionStart.reset();
    m_sectionStop.reset();
    m_jumpInfo.reset();
    m_fineInfo.reset();
}

void MusicXmlInput::AddLayerElement(Layer *layer, LayerElement *element, int duration)
{
    assert(layer);
    assert(element);

    int currTime = 0;
    if (m_layerEndTimes.contains(layer)) currTime = m_layerEndTimes.at(layer);
    if ((layer->GetChildren().size() == 0 && m_durTotal > 0) || currTime < m_durTotal) {
        this->FillSpace(layer, m_durTotal - currTime, true);
    }

    if (m_elementStackMap.at(layer).empty()) {
        layer->AddChild(element);
    }
    else {
        m_elementStackMap.at(layer).back()->AddChild(element);
    }
    // Recheck if AddChild was successful
    if (!element->GetParent()) return;

    m_layerEndTimes[layer] = m_durTotal + duration;
    if (!element->IsAnyOf(std::array{ BEAM, GRACEGRP, TUPLET })) {
        m_layerTimes[layer].emplace(m_durTotal + duration, element);
    }
}

Layer *MusicXmlInput::SelectLayer(pugi::xml_node node, Measure *measure)
{
    // If value is initialized - get current layer
    if (m_isLayerInitialized) return m_currentLayer;

    // Find voice number of node
    short int layerNum = (node.child("voice")) ? node.child("voice").text().as_int() : 1;
    if (layerNum < 1) {
        LogWarning("MusicXML import: Layer %d cannot be found", layerNum);
        layerNum = 1;
    }

    // If not initialized and layer is not set - get first layer in the first staff
    if (!m_currentLayer) {
        Staff *staff = vrv_cast<Staff *>(measure->GetChild(0, STAFF));
        assert(staff);
        m_currentLayer = SelectLayer(layerNum, staff);
        m_isLayerInitialized = true;
        return m_currentLayer;
    }

    // if not, take staff info of node element
    short int staffNum = (node.child("staff")) ? node.child("staff").text().as_int() : 1;
    if ((staffNum < 1) || (staffNum > measure->GetStaffCount())) {
        LogWarning("MusicXML import: Staff %d cannot be found", staffNum);
        staffNum = 1;
    }
    staffNum--;
    Staff *staff = vrv_cast<Staff *>(measure->GetChild(staffNum, STAFF));
    assert(staff);
    m_currentLayer = SelectLayer(layerNum, staff);

    m_isLayerInitialized = true;
    return m_currentLayer;
}

Layer *MusicXmlInput::SelectLayer(short int staffNum, Measure *measure)
{
    staffNum--;
    Staff *staff = vrv_cast<Staff *>(measure->GetChild(staffNum, STAFF));
    assert(staff);
    // layer -1 means the first one
    return SelectLayer(-1, staff);
}

Layer *MusicXmlInput::SelectLayer(short int layerNum, Staff *staff)
{
    Layer *layer = NULL;
    // no layer specified, return the first one (if any)
    if (layerNum == -1) {
        if (staff->GetChildCount() > 0) {
            layer = dynamic_cast<Layer *>(staff->GetChild(0));
        }
        // otherwise set @n to 1
        layerNum = 1;
    }
    else {
        AttNIntegerComparison comparisonLayer(LAYER, layerNum);
        layer = vrv_cast<Layer *>(staff->FindDescendantByComparison(&comparisonLayer, 1));
    }
    if (layer) return layer;
    // else add it
    // add at least one layer
    layer = new Layer();
    layer->SetN(layerNum);
    staff->AddChild(layer);
    std::vector<LayerElement *> stack;
    m_elementStackMap[layer] = stack;
    return layer;
}

void MusicXmlInput::RemoveLastFromStack(ClassId classId, Layer *layer)
{
    std::vector<LayerElement *>::reverse_iterator riter;
    for (riter = m_elementStackMap.at(layer).rbegin(); riter != m_elementStackMap.at(layer).rend(); ++riter) {
        if ((*riter)->Is(classId)) {
            m_elementStackMap.at(layer).erase((riter + 1).base());
            return;
        }
    }
}

bool MusicXmlInput::IsInStack(ClassId classId, Layer *layer)
{
    return (m_elementStackMap.at(layer).end()
        != std::find_if(m_elementStackMap.at(layer).begin(), m_elementStackMap.at(layer).end(),
            [classId](LayerElement *element) { return element->Is(classId); }));
}

void MusicXmlInput::FillSpace(Layer *layer, int dur, bool withClefs, int offset)
{
    assert(layer);

    // Split spaces to take into account pending clef changes in that layer
    if (withClefs && !m_clefChangeQueue.empty()) {
        std::list<int> durs;
        int processed = 0;
        for (auto &clefChange : m_clefChangeQueue) {
            if (clefChange.m_layer != layer) continue;
            if (clefChange.m_scoreOnset < dur) {
                durs.push_back(clefChange.m_scoreOnset - processed);
                processed = clefChange.m_scoreOnset;
            }
        }
        if (processed > 0 && processed < dur) {
            durs.push_back(dur - processed);
        }
        if (!durs.empty()) {
            int processed = 0;
            for (auto durList : durs) {
                // Call it recursively with split durations and the processed offset
                this->FillSpace(layer, durList, false, processed);
                processed += durList;
            }
            return;
        }
    }

    std::string durStr;
    while (dur > 0) {
        double quarters = (double)dur / (double)m_ppq;
        quarters = pow(2, floor(log(quarters) / log(2)));
        // limit space for now
        if (quarters > 2) quarters = 2;
        durStr = std::to_string(int(4 / quarters));

        Space *space = new Space();
        space->SetDur(space->AttDurationLog::StrToDuration(durStr));
        space->SetDurPpq(m_ppq * quarters);
        if (m_elementStackMap.at(layer).empty()) {
            layer->AddChild(space);
        }
        else {
            m_elementStackMap.at(layer).back()->AddChild(space);
        }
        dur -= m_ppq * quarters;
        offset += m_ppq * quarters;
        m_layerTimes[layer].emplace(offset, space);
    }
}

void MusicXmlInput::GenerateID(pugi::xml_node node)
{
    std::string id = std::string(node.name()).at(0) + Object::GenerateHashID();
    node.append_attribute("xml:id").set_value(id.c_str());
}

void MusicXmlInput::SetIDFromNode(Object *object, const pugi::xml_node node)
{
    const pugi::xpath_node xpathNode(node);
    this->SetIDFromNodes(object, pugi::xpath_node_set(&xpathNode, &xpathNode + 1));
}

void MusicXmlInput::SetIDFromNodes(Object *object, pugi::xpath_node_set nodes)
{
    assert(object);

    // A union such as "dynamics|words" is not in document order, and the first child in the document wins
    nodes.sort();
    pugi::xml_node sharedNode; // the node, when it already gave the first taken id to another element
    std::string takenID;
    for (const pugi::xpath_node &xpathNode : nodes) {
        const std::string id = xpathNode.node().attribute("id").as_string();
        if (id.empty()) continue;
        std::map<std::string, pugi::xml_node>::const_iterator assigned = m_assignedIDs.find(id);
        if (assigned == m_assignedIDs.end()) {
            m_assignedIDs[id] = xpathNode.node();
            object->SetID(id);
            return;
        }
        if (takenID.empty()) {
            takenID = id;
            if (assigned->second == xpathNode.node()) sharedNode = xpathNode.node();
        }
    }
    if (takenID.empty()) return;
    if (sharedNode) {
        // Valid input: Verovio draws this child in two elements (words in both a dynam and a tempo); the first has it
        LogInfo("MusicXML import: <%s> '%s' is drawn in more than one element and its id goes to the first, so this "
                "%s keeps a generated id",
            sharedNode.name(), takenID.c_str(), object->GetClassName().c_str());
    }
    else {
        LogWarning("MusicXML import: id '%s' is already used, so a %s keeps a generated id", takenID.c_str(),
            object->GetClassName().c_str());
    }
}

void MusicXmlInput::SetMarkID(
    Object *object, const pugi::xml_node note, const pugi::xml_node mark, const std::string &suffix)
{
    assert(object);

    // Only an element is a mark. Text directly inside <technical> (invalid MusicXML) is read as an artic, as upstream
    // reads it; it has no name to derive an id from, so it keeps its generated id.
    if (mark.type() != pugi::node_element) return;

    std::string id = mark.attribute("id").as_string();
    if (!id.empty() && suffix.empty()) {
        this->SetIDFromNode(object, mark);
        return;
    }
    if (id.empty()) {
        id = note.attribute("id").as_string();
        // A note without an id gives no derived id: the element keeps its generated id
        if (id.empty()) return;
        id += std::string(".") + mark.name();
        // The n-th element of that name among the note's descendants, in document order, adds ".<n>" from n = 2.
        // The names are compared, not put in an XPath: the parser accepts names the XPath lexer rejects (a:b:mordent).
        pugi::xpath_node_set descendants = note.select_nodes(".//*");
        descendants.sort();
        int n = 1;
        for (const pugi::xpath_node &xpathNode : descendants) {
            if (xpathNode.node() == mark) break;
            if (!std::strcmp(xpathNode.node().name(), mark.name())) ++n;
        }
        if (n > 1) id += "." + std::to_string(n);
    }
    id += suffix;
    // The duplicate check of SetIDFromNodes: an id goes to one element only
    if (m_assignedIDs.find(id) != m_assignedIDs.end()) {
        LogWarning("MusicXML import: id '%s' is already used, so a %s keeps a generated id", id.c_str(),
            object->GetClassName().c_str());
        return;
    }
    m_assignedIDs[id] = mark;
    object->SetID(id);
}

bool MusicXmlInput::ReadTenths(const pugi::xml_node node, const char *attribute, data_MEASUREMENTSIGNED &value) const
{
    const pugi::xml_attribute tenths = node.attribute(attribute);
    if (!tenths) return false;
    value.SetVu(tenths.as_double() / 5.0);
    return true;
}

void MusicXmlInput::SetOffsetsFromNode(OffsetInterface *element, const pugi::xml_node node) const
{
    const pugi::xpath_node xpathNode(node);
    this->SetOffsetsFromNodes(element, pugi::xpath_node_set(&xpathNode, &xpathNode + 1));
}

void MusicXmlInput::SetOffsetsFromNodes(OffsetInterface *element, pugi::xpath_node_set nodes) const
{
    assert(element);

    // As for ids, the first node in the document that has the attribute gives it
    nodes.sort();
    data_MEASUREMENTSIGNED value;
    for (const pugi::xpath_node &xpathNode : nodes) {
        if (!element->HasHo() && this->ReadTenths(xpathNode.node(), "relative-x", value)) element->SetHo(value);
        if (!element->HasVo() && this->ReadTenths(xpathNode.node(), "relative-y", value)) element->SetVo(value);
    }
}

void MusicXmlInput::SetSlurStartOffsets(Slur *slur, const pugi::xml_node node) const
{
    assert(slur);

    data_MEASUREMENTSIGNED value;
    if (this->ReadTenths(node, "relative-x", value)) slur->SetStartho(value);
    if (this->ReadTenths(node, "relative-y", value)) slur->SetStartvo(value);
}

void MusicXmlInput::SetSlurEndOffsets(Slur *slur, const pugi::xml_node node) const
{
    assert(slur);

    data_MEASUREMENTSIGNED value;
    if (this->ReadTenths(node, "relative-x", value)) slur->SetEndho(value);
    if (this->ReadTenths(node, "relative-y", value)) slur->SetEndvo(value);
}

void MusicXmlInput::SetSlurBezier(Slur *slur, const pugi::xml_node start, const pugi::xml_node stop) const
{
    assert(slur);

    // c1 comes from the start and c2 from the stop. A missing coordinate is 0 (a writer can leave out a coordinate
    // that is 0), so only a slur without any keeps Verovio's shape.
    const pugi::xml_attribute coordinates[4] = { start.attribute("bezier-x"), start.attribute("bezier-y"),
        stop.attribute("bezier-x"), stop.attribute("bezier-y") };
    bool hasCoordinate = false;
    for (const pugi::xml_attribute &coordinate : coordinates) {
        if (coordinate) hasCoordinate = true;
    }
    if (!hasCoordinate) return;

    // Tenths to vu (tenths / 5), as for offsets
    std::string bezier;
    for (const pugi::xml_attribute &coordinate : coordinates) {
        if (!bezier.empty()) bezier += " ";
        bezier += StringFormat("%g", coordinate.as_double() / 5.0);
    }
    slur->SetBezier(bezier);
}

void MusicXmlInput::SetHairpinStartOffsets(Hairpin *hairpin, const pugi::xml_node node) const
{
    assert(hairpin);

    // Verovio does not draw a hairpin's ho, and startvo would tilt it: the start's relative-y moves it all (vo)
    data_MEASUREMENTSIGNED value;
    if (this->ReadTenths(node, "relative-x", value)) hairpin->SetStartho(value);
    if (this->ReadTenths(node, "relative-y", value)) hairpin->SetVo(value);
}

void MusicXmlInput::SetHairpinEndOffsets(Hairpin *hairpin, const pugi::xml_node node) const
{
    assert(hairpin);

    // The stop's relative-y is not read: the start's relative-y already places the whole hairpin
    data_MEASUREMENTSIGNED value;
    if (this->ReadTenths(node, "relative-x", value)) hairpin->SetEndho(value);
}

void MusicXmlInput::SetLineStartOffsets(ControlElement *line, const pugi::xml_node node) const
{
    assert(line);
    OffsetSpanningInterface *interface = line->GetOffsetSpanningInterface();
    assert(interface);

    // As a hairpin's: the start's relative-x moves the start (startho), and its relative-y the whole line (vo), as a
    // level line draws no startvo
    data_MEASUREMENTSIGNED value;
    if (this->ReadTenths(node, "relative-x", value)) interface->SetStartho(value);
    if (this->ReadTenths(node, "relative-y", value)) line->SetVo(value);
}

void MusicXmlInput::SetLineEndOffsets(ControlElement *line, const pugi::xml_node node) const
{
    assert(line);
    OffsetSpanningInterface *interface = line->GetOffsetSpanningInterface();
    assert(interface);

    // The stop's relative-y is not read: the start's relative-y already places the whole line
    data_MEASUREMENTSIGNED value;
    if (this->ReadTenths(node, "relative-x", value)) interface->SetEndho(value);
}

void MusicXmlInput::SetSpanStartOffsets(OffsetSpanningInterface *line, const pugi::xml_node node) const
{
    assert(line);

    // A line free at both ends: each end moves on its own, as a slur's do
    data_MEASUREMENTSIGNED value;
    if (this->ReadTenths(node, "relative-x", value)) line->SetStartho(value);
    if (this->ReadTenths(node, "relative-y", value)) line->SetStartvo(value);
}

void MusicXmlInput::SetSpanEndOffsets(OffsetSpanningInterface *line, const pugi::xml_node node) const
{
    assert(line);

    data_MEASUREMENTSIGNED value;
    if (this->ReadTenths(node, "relative-x", value)) line->SetEndho(value);
    if (this->ReadTenths(node, "relative-y", value)) line->SetEndvo(value);
}

//////////////////////////////////////////////////////////////////////////////
// Tie and slurs stack management

void MusicXmlInput::OpenTie(Note *note, Tie *tie, int layerNum)
{
    tie->SetStartid("#" + note->GetID());
    m_tieStack.push_back(musicxml::OpenTie(tie, note, layerNum));
}

void MusicXmlInput::CloseTie(Note *note, int layerNum, pugi::xml_node tieNode)
{
    // Add notes matching an open tie to m_tieStopStack.
    for (const musicxml::OpenTie &tie : m_tieStack) {
        if (this->MatchTieNotes(tie.m_note, note)) {
            m_tieStopStack.push_back(musicxml::CloseTie(note, layerNum, tieNode));
        }
    }
}

bool MusicXmlInput::MatchTieNotes(const Note *start, const Note *end) const
{
    // Staff drawing tuning is not initialized during import, so TAB MIDI pitches cannot be compared yet.
    if (start->HasTabCourse() || end->HasTabCourse()) {
        return start->HasTabCourse() && end->HasTabCourse() && start->HasTabFret() && end->HasTabFret()
            && (start->GetTabCourse() == end->GetTabCourse()) && (start->GetTabFret() == end->GetTabFret());
    }
    return start->IsEnharmonicWith(end);
}

void MusicXmlInput::OpenSlur(
    Measure *measure, short int number, Slur *slur, curvature_CURVEDIR dir, pugi::xml_node slurNode)
{
    // try to match open slur with slur stops within that measure
    for (auto iter = m_slurStopStack.begin(); iter != m_slurStopStack.end(); ++iter) {
        if ((iter->second.m_number == number) && (iter->second.m_measureCount == m_measureCounts.at(measure))) {
            slur->SetEndid("#" + iter->first->GetID());
            slur->SetCurvedir(CombineCurvedir(dir, iter->second.m_curvedir));
            this->SetSlurEndOffsets(slur, iter->second.m_node);
            this->SetSlurBezier(slur, slurNode, iter->second.m_node);
            m_slurStopStack.erase(iter);
            return;
        }
    }
    // create new slur otherwise
    musicxml::OpenSlur openSlur(m_measureCounts.at(measure), number, dir, slurNode);
    m_slurStack.push_back({ slur, openSlur });
}

void MusicXmlInput::CloseSlur(
    Measure *measure, short int number, LayerElement *element, curvature_CURVEDIR dir, pugi::xml_node slurNode)
{
    // try to match slur stop to open slurs by slur number
    std::vector<std::pair<Slur *, musicxml::OpenSlur>>::reverse_iterator riter;
    for (riter = m_slurStack.rbegin(); riter != m_slurStack.rend(); ++riter) {
        if (riter->second.m_number == number) {
            riter->first->SetEndid("#" + element->GetID());
            riter->first->SetCurvedir(CombineCurvedir(riter->second.m_curvedir, dir));
            this->SetSlurEndOffsets(riter->first, slurNode);
            this->SetSlurBezier(riter->first, riter->second.m_node, slurNode);
            m_slurStack.erase(std::next(riter).base());
            return;
        }
    }
    // add to m_slurStopStack, if not able to be closed
    musicxml::CloseSlur closeSlur(m_measureCounts.at(measure), number, dir, slurNode);
    m_slurStopStack.push_back({ element, closeSlur });
}

void MusicXmlInput::CloseBeamSpan(Staff *staff, Layer *layer, LayerElement *element)
{
    for (auto riter = m_beamspanStack.rbegin(); riter != m_beamspanStack.rend(); ++riter) {
        if ((riter->second.first == staff->GetN()) || (riter->second.second == layer->GetN())) {
            riter->first->SetEndid("#" + element->GetID());
            m_beamspanStack.erase(std::next(riter).base());
            return;
        }
    }
}

//////////////////////////////////////////////////////////////////////////////
// Text rendering

std::string MusicXmlInput::GetWordsOrDynamicsText(const pugi::xml_node node) const
{
    if (IsElement(node, "words")) {
        return GetContent(node);
    }
    if (IsElement(node, "dynamics")) {
        std::string dynamStr;
        for (pugi::xml_node xmlDynamPart : node.children()) {
            if (std::string(xmlDynamPart.name()) == "other-dynamics") {
                if (xmlDynamPart != node.first_child()) dynamStr += " ";
                dynamStr += xmlDynamPart.text().as_string();
                if (xmlDynamPart != node.last_child()) dynamStr += " ";
            }
            else {
                dynamStr += xmlDynamPart.name();
            }
        }
        return dynamStr;
    }
    return std::string();
}

void MusicXmlInput::TextRendition(const pugi::xpath_node_set words, ControlElement *element) const
{
    for (pugi::xpath_node_set::const_iterator it = words.begin(); it != words.end(); ++it) {
        pugi::xml_node textNode = it->node();
        pugi::xml_node soundNode = textNode.parent().next_sibling("sound");
        std::string textStr = GetWordsOrDynamicsText(textNode);
        std::string textColor = textNode.attribute("color").as_string();
        Object *textParent = element;
        if (!std::strncmp(textNode.name(), "symbol", 6)) {
            Symbol *symbol = new Symbol();
            symbol->SetGlyphAuth("smufl");
            symbol->SetColor(textColor);
            symbol->SetGlyphName(textNode.text().as_string());
            element->AddChild(symbol);
            continue;
        }
        else if (!std::strncmp(textNode.name(), "coda", 4) || !std::strncmp(textNode.name(), "segno", 5)) {
            // for cases we have coda/segno and text in one direction
            Symbol *symbol = new Symbol();
            symbol->SetGlyphAuth("smufl");
            symbol->SetColor(textColor);
            symbol->SetGlyphName(textNode.name());
            element->AddChild(symbol);
            continue;
        }
        else if (textNode.attribute("xml:lang") || textNode.attribute("xml:space") || textNode.attribute("color")
            || textNode.attribute("halign") || textNode.attribute("font-family") || textNode.attribute("font-style")
            || textNode.attribute("font-weight") || textNode.attribute("enclosure")) {
            Rend *rend = new Rend();
            rend->SetLang(textNode.attribute("xml:lang").as_string());
            rend->SetColor(textColor);
            rend->SetHalign(
                rend->AttHorizontalAlign::StrToHorizontalalignment(textNode.attribute("halign").as_string()));
            rend->SetSpace(textNode.attribute("xml:space").as_string());
            rend->SetFontfam(textNode.attribute("font-family").as_string());
            rend->SetFontstyle(rend->AttTypography::StrToFontstyle(textNode.attribute("font-style").as_string()));
            rend->SetFontweight(rend->AttTypography::StrToFontweight(textNode.attribute("font-weight").as_string()));
            rend->SetRend(ConvertEnclosure(textNode.attribute("enclosure").as_string()));
            element->AddChild(rend);
            textParent = rend;
        }
        else if (soundNode && !(soundNode.attribute("dynamics") || soundNode.attribute("tempo"))) {
            Rend *rend = new Rend();
            rend->SetHalign(HORIZONTALALIGNMENT_right);
            element->AddChild(rend);
            textParent = rend;
        }
        // Whitespace line breaks are significant in MusicXML => split into lines
        std::stringstream sstream(textStr);
        std::string line;
        bool firstLine = true;
        while (std::getline(sstream, line)) {
            if (!firstLine) {
                textParent->AddChild(new Lb());
            }
            Text *text = new Text();
            text->SetText(UTF8to32(line));
            textParent->AddChild(text);
            firstLine = false;
        }
    }
}

//////////////////////////////////////////////////////////////////////////////
// Style part and group names

std::string MusicXmlInput::StyleLabel(pugi::xml_node display)
{
    std::string displayText;
    for (pugi::xml_node child : display.children()) {
        if (!std::strncmp(child.name(), "display", 7)) displayText += child.text().as_string();
        if (!std::strncmp(child.name(), "accidental", 10)) displayText += ConvertFigureGlyph(child.text().as_string());
    }
    return displayText;
}

//////////////////////////////////////////////////////////////////////////////
// Print Metronome

void MusicXmlInput::PrintMetronome(pugi::xml_node metronome, Tempo *tempo)
{
    std::string rawText;

    const Text *tempoText = vrv_cast<const Text *>(tempo->FindDescendantByType(TEXT, 1));
    if (tempoText) {
        // if there is a tempo text, insert a space
        std::string tempoString = UTF32to8(tempoText->GetText());
        if (!isspace(tempoString.back())) {
            Text *text = new Text();
            text->SetText(UTF8to32(" "));
            tempo->AddChild(text);
        }
    }

    bool paren = false;
    if (metronome.attribute("parentheses").as_bool()) {
        Text *text = new Text();
        text->SetText(UTF8to32("("));
        tempo->AddChild(text);
        paren = true;
    }

    // build a sequence based on the elements present in the metronome
    std::list<std::pair<MetronomeElements, std::string>> metronomeElements;
    for (pugi::xml_node child : metronome.children()) {
        if ("beat-unit-dot" == std::string(child.name())) {
            metronomeElements.emplace_back(std::make_pair(MetronomeElements::BEAT_UNIT_DOT, ""));
        }
        else if ("beat-unit" == std::string(child.name())) {
            if (!metronomeElements.empty()) {
                metronomeElements.emplace_back(std::make_pair(MetronomeElements::SEPARATOR, " = "));
            }
            metronomeElements.emplace_back(std::make_pair(MetronomeElements::BEAT_UNIT, child.text().as_string()));
        }
        else if ("per-minute" == std::string(child.name())) {
            if (!metronomeElements.empty()) {
                metronomeElements.emplace_back(std::make_pair(MetronomeElements::SEPARATOR, " = "));
            }
            metronomeElements.emplace_back(std::make_pair(MetronomeElements::PER_MINUTE, child.text().as_string()));
        }
    }

    bool start = true;
    // process metronome element sequence
    for (auto iter = metronomeElements.begin(); iter != metronomeElements.end(); ++iter) {
        switch (iter->first) {
            case MetronomeElements::BEAT_UNIT: {
                std::u32string verovioText = ConvertTypeToVerovioText(iter->second);
                // find separator or use end() if there is no separator
                const auto separator = std::find_if(iter, metronomeElements.end(),
                    [](const auto pair) { return pair.first == MetronomeElements::SEPARATOR; });
                const short int dotCount = (short int)std::count_if(
                    iter, separator, [](const auto pair) { return pair.first == MetronomeElements::BEAT_UNIT_DOT; });
                for (short int i = 0; i < dotCount; ++i) {
                    verovioText += UTF8to32(" ");
                    verovioText += U"\xECB7"; // SMUFL augmentation dot
                }
                // set @mmUnit and @mmDots attributes only based on the first beat-unit in the sequence
                if (start) {
                    tempo->SetMmUnit(ConvertTypeToDur(iter->second));
                    if (dotCount) tempo->SetMmDots(dotCount);
                    start = false;
                }
                if (!verovioText.empty()) {
                    Rend *rend = new Rend;
                    rend->SetGlyphAuth("smufl");
                    Text *text = new Text();
                    text->SetText(verovioText);
                    rend->AddChild(text);
                    tempo->AddChild(rend);
                }
                break;
            }
            case MetronomeElements::BEAT_UNIT_DOT: {
                // don't do anything here, dots are counted in the BEAT_UNIT section
                break;
            }
            case MetronomeElements::PER_MINUTE: {
                // Use the first floating-point number on the line to set @mm:
                std::string matches("0123456789");
                std::size_t offset = iter->second.find_first_of(matches);
                if (offset < iter->second.length()) {
                    const double mmval = std::stod(iter->second.substr(offset));
                    tempo->SetMm(mmval);
                }
                if (!iter->second.empty()) {
                    Text *text = new Text();
                    text->SetText(UTF8to32(iter->second));
                    tempo->AddChild(text);
                }
                break;
            }
            case MetronomeElements::SEPARATOR: {
                Text *text = new Text();
                text->SetText(UTF8to32(iter->second));
                tempo->AddChild(text);
                break;
            }
        }
    }

    if (paren) {
        Text *text = new Text();
        text->SetText(UTF8to32(")"));
        tempo->AddChild(text);
    }
}

//////////////////////////////////////////////////////////////////////////////
// Parsing methods

bool MusicXmlInput::ReadMusicXml(pugi::xml_node root)
{
    assert(root);

    m_sourceMeasures.clear();

    // check for multimetric music
    bool multiMetric = root.select_node("/score-partwise/part/measure[@non-controlling='yes']");
    if (multiMetric) {
        LogError("MusicXML import: Multimetric music detected. Import cancelled.");
        // Folio: fail the import instead of calling exit(1), which ends the whole process or WebAssembly module
        return false;
    }

    this->ReadMusicXmlTitle(root);

    // the mdiv
    Mdiv *mdiv = new Mdiv();
    mdiv->SetVisibility(Visible);
    m_doc->AddChild(mdiv);
    // the score
    Score *score = new Score();
    mdiv->AddChild(score);
    // the section
    Section *section = new Section();
    score->AddChild(section);
    m_sections.push_back({ musicxml::SectionInfo(), {} });
    m_writtenKeys.clear();
    // initialize layout
    if (root.select_node("/score-partwise/part/measure/print[@new-system or @new-page]")) {
        m_layoutInformation = LAYOUT_ENCODED;
        if (!root.select_node("/score-partwise/part[1]/measure[1]/print[@new-system or @new-page]")) {
            // always start with a new page
            Pb *pb = new Pb();
            section->AddChild(pb);
        }
    }

    // Folio: score-wide system and staff distances
    this->ReadMusicXmlDefaultsLayout(root, score->GetScoreDef());

    pugi::xpath_node layout = root.select_node("/score-partwise/defaults/page-layout");
    const float bottom = layout.node().select_node("page-margins/bottom-margin").node().text().as_float();

    // generate page head
    pugi::xpath_node_set credits = root.select_nodes("/score-partwise/credit[@page='1']/credit-words");
    if (!credits.empty()) {
        PgHead *head = NULL;
        PgFoot *foot = NULL;
        for (pugi::xpath_node_set::const_iterator it = credits.begin(); it != credits.end(); ++it) {
            pugi::xpath_node words = *it;
            Rend *rend = new Rend();
            // Folio: the credit-words id becomes the rend's, unless an element already has it
            this->SetIDFromNode(rend, words.node());
            std::string lang = words.node().attribute("xml:lang").as_string();
            rend->SetColor(words.node().attribute("color").as_string());
            rend->SetHalign(
                rend->AttHorizontalAlign::StrToHorizontalalignment(words.node().attribute("justify").as_string()));
            rend->SetValign(
                rend->AttVerticalAlign::StrToVerticalalignment(words.node().attribute("valign").as_string()));
            rend->SetFontstyle(rend->AttTypography::StrToFontstyle(words.node().attribute("font-style").as_string()));
            // Folio: a font-size that is a decimal number above 0 is the size in points. Any other value (a CSS
            // keyword, a number with a unit, nothing) is ignored, and the credit keeps the running element's size.
            const std::string fontSize = words.node().attribute("font-size").as_string();
            static const std::regex decimal("[+-]?([0-9]+(\\.[0-9]*)?|\\.[0-9]+)");
            if (std::regex_match(fontSize, decimal)) {
                const double points = std::strtod(fontSize.c_str(), NULL);
                if (std::isfinite(points) && (points > 0.0)) {
                    data_FONTSIZE size;
                    size.SetFontSizeNumeric(points, FONTSIZENUMERIC_pt);
                    rend->SetFontsize(size);
                }
            }
            rend->SetFontweight(
                rend->AttTypography::StrToFontweight(words.node().attribute("font-weight").as_string()));
            // Folio: whitespace line breaks are significant in MusicXML => split into lines, as for <words>; a
            // carriage return ending a line (a Windows line end) is dropped
            std::stringstream sstream(words.node().text().as_string());
            std::string line;
            bool firstLine = true;
            while (std::getline(sstream, line)) {
                if (!line.empty() && (line.back() == '\r')) {
                    line.pop_back();
                }
                if (!firstLine) {
                    rend->AddChild(new Lb());
                }
                Text *text = new Text();
                text->SetText(UTF8to32(line));
                rend->AddChild(text);
                firstLine = false;
            }
            // An empty credit keeps its one empty text, as upstream
            if (firstLine) {
                rend->AddChild(new Text());
            }
            if (words.node().attribute("default-y").as_float() < 2 * bottom) {
                if (!foot) {
                    foot = new PgFoot();
                    // Folio: the footer made from page-1 credits is page 1's
                    foot->SetFunc(PGFUNC_first);
                }
                foot->AddChild(rend);
            }
            else {
                if (!head) {
                    head = new PgHead();
                }
                head->SetFunc(PGFUNC_first);
                head->AddChild(rend);
            }
        }
        if (head) {
            assert(score->GetScoreDef());
            score->GetScoreDef()->AddChild(head);
        }
        if (foot) {
            assert(score->GetScoreDef());
            score->GetScoreDef()->AddChild(foot);
        }
    }

    std::vector<StaffGrp *> m_staffGrpStack;
    StaffGrp *staffGrp = new StaffGrp();
    assert(score->GetScoreDef());
    score->GetScoreDef()->AddChild(staffGrp);
    m_staffGrpStack.push_back(staffGrp);

    short int staffOffset = 0;
    m_octDis.push_back(0);

    pugi::xpath_node scoreMidiBpm = root.select_node("/score-partwise/part[1]/measure[1]/sound[@tempo][1]");
    if (scoreMidiBpm) {
        assert(score->GetScoreDef());
        score->GetScoreDef()->SetMidiBpm(scoreMidiBpm.node().attribute("tempo").as_double());
    }

    pugi::xpath_node_set partListChildren = root.select_nodes("/score-partwise/part-list/*");
    for (pugi::xpath_node_set::const_iterator it = partListChildren.begin(); it != partListChildren.end(); ++it) {
        pugi::xpath_node xpathNode = *it;
        if (IsElement(xpathNode.node(), "part-group")) {
            if (HasAttributeWithValue(xpathNode.node(), "type", "start")) {
                StaffGrp *staffGrp = new StaffGrp();
                // read the group-symbol (MEI @symbol)
                const std::string groupGymbol = xpathNode.node().child("group-symbol").text().as_string();
                if (!groupGymbol.empty()) {
                    GrpSym *grpSym = new GrpSym();
                    if (groupGymbol == "brace") {
                        grpSym->SetSymbol(staffGroupingSym_SYMBOL_brace);
                    }
                    else if (groupGymbol == "line") {
                        grpSym->SetSymbol(staffGroupingSym_SYMBOL_line);
                    }
                    else if (groupGymbol == "bracket") {
                        grpSym->SetSymbol(staffGroupingSym_SYMBOL_bracket);
                    }
                    else if (groupGymbol == "square") {
                        grpSym->SetSymbol(staffGroupingSym_SYMBOL_bracketsq);
                    }
                    staffGrp->AddChild(grpSym);
                }
                const std::string groupBarline = xpathNode.node().child("group-barline").text().as_string();
                if (!groupBarline.empty()) staffGrp->SetBarThru((groupBarline == "no") ? BOOLEAN_false : BOOLEAN_true);
                if (groupBarline == "Mensurstrich") staffGrp->SetBarMethod(BARMETHOD_mensur);
                // now stack it
                const std::string groupName
                    = GetContentOfChild(xpathNode.node(), "group-name[not(@print-object='no')]");
                const std::string groupAbbr
                    = GetContentOfChild(xpathNode.node(), "group-abbreviation[not(@print-object='no')]");
                if (!groupName.empty() && !m_label) {
                    m_label = new Label();
                    if (xpathNode.node().select_node("group-name-display[not(@print-object='no')]")) {
                        const std::string name = StyleLabel(xpathNode.node().child("group-name-display"));
                        Text *text = new Text();
                        text->SetText(UTF8to32(name));
                        m_label->AddChild(text);
                    }
                    else {
                        Text *text = new Text();
                        text->SetText(UTF8to32(groupName));
                        m_label->AddChild(text);
                    }
                    staffGrp->AddChild(m_label);
                    m_label = NULL;
                }
                if (!groupAbbr.empty() && !m_labelAbbr) {
                    m_labelAbbr = new LabelAbbr();
                    if (xpathNode.node().select_node("group-abbreviation-display[not(@print-object='no')]")) {
                        const std::string name = StyleLabel(xpathNode.node().child("group-abbreviation-display"));
                        Text *text = new Text();
                        text->SetText(UTF8to32(name));
                        m_labelAbbr->AddChild(text);
                    }
                    else {
                        Text *text = new Text();
                        text->SetText(UTF8to32(groupAbbr));
                        m_labelAbbr->AddChild(text);
                    }
                    staffGrp->AddChild(m_labelAbbr);
                    m_labelAbbr = NULL;
                }
                m_staffGrpStack.back()->AddChild(staffGrp);
                m_staffGrpStack.push_back(staffGrp);
            }
            // this is the end of a part-group - we assume each opened part-group to be closed
            else {
                m_staffGrpStack.pop_back();
            }
        }
        else if (IsElement(xpathNode.node(), "score-part")) {
            // get the attributes element of the first measure of the part
            const std::string partId = xpathNode.node().attribute("id").as_string();
            std::string xpath = StringFormat("/score-partwise/part[@id='%s']/measure[1]", partId.c_str());
            pugi::xpath_node partFirstMeasure = root.select_node(xpath.c_str());
            if (!partFirstMeasure.node().child("attributes")) {
                LogWarning("MusicXML import: Could not find the 'attributes' element in the first "
                           "measure of part '%s'",
                    partId.c_str());
                continue;
            }
            // part-name should be revised, as soon MEI can suppress labels
            const std::string partName = GetContentOfChild(xpathNode.node(), "part-name[not(@print-object='no')]");
            const std::string partAbbr
                = GetContentOfChild(xpathNode.node(), "part-abbreviation[not(@print-object='no')]");
            pugi::xml_node midiInstrument = xpathNode.node().child("midi-instrument");
            if (!partName.empty() && !m_label) {
                m_label = new Label();
                if (xpathNode.node().select_node("part-name-display[not(@print-object='no')]")) {
                    const std::string name = StyleLabel(xpathNode.node().child("part-name-display"));
                    Text *text = new Text();
                    text->SetText(UTF8to32(name));
                    m_label->AddChild(text);
                }
                else {
                    std::stringstream sstream(partName);
                    std::string line;
                    bool firstLine = true;
                    while (std::getline(sstream, line)) {
                        if (!firstLine) {
                            m_label->AddChild(new Lb());
                        }
                        Text *text = new Text();
                        text->SetText(UTF8to32(line));
                        m_label->AddChild(text);
                        firstLine = false;
                    }
                }
            }
            if (!partAbbr.empty() && !m_labelAbbr) {
                m_labelAbbr = new LabelAbbr();
                if (xpathNode.node().select_node("part-abbreviation-display[not(@print-object='no')]")) {
                    const std::string name = StyleLabel(xpathNode.node().child("part-abbreviation-display"));
                    Text *text = new Text();
                    text->SetText(UTF8to32(name));
                    m_labelAbbr->AddChild(text);
                }
                else {
                    std::stringstream sstream(partAbbr);
                    std::string line;
                    bool firstLine = true;
                    while (std::getline(sstream, line)) {
                        if (!firstLine) {
                            m_labelAbbr->AddChild(new Lb());
                        }
                        Text *text = new Text();
                        text->SetText(UTF8to32(line));
                        m_labelAbbr->AddChild(text);
                        firstLine = false;
                    }
                }
            }
            if (midiInstrument && !m_instrdef) {
                m_instrdef = new InstrDef;
                m_instrdef->SetMidiInstrname(m_instrdef->AttMidiInstrument::StrToMidinames(
                    midiInstrument.child("midi-name").text().as_string()));
                pugi::xml_node midiChannel = midiInstrument.child("midi-channel");
                if (midiChannel) m_instrdef->SetMidiChannel(midiChannel.text().as_int() - 1);
                // pugi::xml_node midiPan = midiInstrument.child("pan");
                // if (midiPan) instrdef->SetMidiPan(midiPan.text().as_int());
                pugi::xml_node midiProgram = midiInstrument.child("midi-program");
                if (midiProgram) m_instrdef->SetMidiInstrnum(midiProgram.text().as_int() - 1);
                pugi::xml_node midiVolume = midiInstrument.child("volume");
                if (midiVolume) m_instrdef->SetMidiVolume(midiVolume.text().as_int());
            }
            // MIDI keys of unpitched notes, only for parts playing on the percussion channel 10
            const pugi::xpath_node_set midiInstruments = xpathNode.node().select_nodes("midi-instrument");
            const bool isPercussion = (midiInstrument.child("midi-channel").text().as_int() == 10);
            for (const pugi::xpath_node &instrument : midiInstruments) {
                const int key = instrument.node().child("midi-unpitched").text().as_int();
                if (!isPercussion || (key < 1) || (key > 128)) continue;
                m_unpitchedKeys[partId][instrument.node().attribute("id").as_string()] = key - 1;
                if (midiInstruments.size() == 1) m_unpitchedKeys[partId][""] = key - 1;
            }
            // create the staffDef(s)
            StaffGrp *partStaffGrp = new StaffGrp();
            partStaffGrp->SetID(partId.c_str());
            // The staff-definition pass relabels every attributes element it consumed as mei-read.
            const bool staffGroups = m_doc->GetOptions()->m_staffGroups.GetValue();
            const pugi::xml_node partSymbol = staffGroups
                ? partFirstMeasure.node().select_node("attributes/part-symbol").node()
                : pugi::xml_node();
            const short int nbStaves
                = ReadMusicXmlPartAttributesAsStaffDef(partFirstMeasure.node(), partStaffGrp, staffOffset);
            this->SetDefaultStaffDistances(partStaffGrp, staffOffset);
            // if we have more than one staff in the part we create a new staffGrp
            if (nbStaves > 1) {
                partStaffGrp->SetBarThru(BOOLEAN_true);
                const bool always = m_doc->GetOptions()->m_condense.GetValue() == CONDENSE_all;
                partStaffGrp->SetMusicXmlPart(staffGroups || always);
                const std::string symbol = partSymbol.text().as_string("brace");
                if ((symbol != "none") && (staffGroups || !m_staffGrpStack.back()->GetChild(0, GRPSYM))) {
                    GrpSym *partGrpSym = new GrpSym();
                    if (symbol == "bracket")
                        partGrpSym->SetSymbol(staffGroupingSym_SYMBOL_bracket);
                    else if (symbol == "square")
                        partGrpSym->SetSymbol(staffGroupingSym_SYMBOL_bracketsq);
                    else if (symbol == "line")
                        partGrpSym->SetSymbol(staffGroupingSym_SYMBOL_line);
                    else
                        partGrpSym->SetSymbol(staffGroupingSym_SYMBOL_brace);
                    partStaffGrp->AddChild(partGrpSym);
                }
                m_staffGrpStack.back()->AddChild(partStaffGrp);
            }
            else {
                m_staffGrpStack.back()->MoveChildrenFrom(partStaffGrp);
                delete partStaffGrp;
            }

            // find the part and read it
            xpath = StringFormat("/score-partwise/part[@id='%s']", partId.c_str());
            pugi::xpath_node part = root.select_node(xpath.c_str());
            if (!part) {
                LogWarning("MusicXML import: Could not find the part '%s'", partId.c_str());
                continue;
            }
            this->ReadMusicXmlPart(part.node(), section, nbStaves, staffOffset);
            // increment the staffOffset for reading the next part
            staffOffset += nbStaves;
        }
        else {
            // do nothing
        }
    }
    // here we could check that there is only one staffGrp left in m_staffGrpStack

    // Folio: with markFixes, each octave shift displaces the notes of its time, now that every part is read (a stop in
    // a later part can close an octave by its number), and before the control elements join their measures
    if (m_doc->GetOptions()->m_markFixes.GetValue()) this->DisplaceOctavesByTime();

    if (m_doc->GetOptions()->m_partKeys.GetValue()) this->InsertWrittenKeys(section, staffOffset);
    this->ProcessClefChangeQueue(section);

    Measure *measure = NULL;
    int measureCount = -1;
    for (auto iter : m_controlElements) {
        if (!measure || (measureCount != iter.first)) {
            measure = this->FindMeasureByCount(iter.first);
            measureCount = iter.first;
        }
        if (!measure) {
            LogWarning("MusicXML import: Element '%s' could not be added to measure %d",
                iter.second->GetClassName().c_str(), iter.first + 1);
            delete iter.second;
            continue;
        }
        measure->AddChild(iter.second);
    }

    // Folio: the distances that <print> set, each in a scoreDef before its measure
    this->InsertSystemLayouts(section);

    // manage sections: create new <section> / <ending> elements and move the corresponding measures into them
    for (auto iter = m_sections.begin(); iter != m_sections.end();) {
        std::vector<Measure *> measures = iter->second;
        if (measures.empty()) {
            iter = m_sections.erase(iter);
            continue;
        }

        Object *target = NULL;
        if (iter->first.m_classId == ENDING) {
            Ending *ending = new Ending();
            // some musicXML exporters tend to ignore the <ending> text, so take @number instead.
            if (iter->first.m_endingInfo.m_text.empty()) {
                ending->SetN(iter->first.m_endingInfo.m_number);
            }
            else {
                ending->SetN(iter->first.m_endingInfo.m_text);
            }
            ending->SetLendsym(LINESTARTENDSYMBOL_angledown); // default, does not need to be written
            if (iter->first.m_endingInfo.m_type == "discontinue") {
                ending->SetLendsym(LINESTARTENDSYMBOL_none); // no ending symbol
            }
            target = ending;
        }
        else {
            target = new Section();
        }

        // remember the target for expansion
        iter->first.m_target = target;
        // insert <section> / <ending> element ahead of first <measure>
        section->InsertBefore(measures.front(), target);
        // go through measures move them info <section> / <ending>
        for (Measure *measure : measures) {
            // also move preceding non-measure siblings
            // keep stacking them in reverse order then transfer them in score order
            Object *sibling = measure;
            std::list<Object *> siblings;
            while ((sibling = section->GetPrevious(sibling))) {
                if (sibling->GetClassId() == SECTION || sibling->GetClassId() == ENDING) break;
                siblings.push_front(sibling);
            }
            for (auto s : siblings) {
                int idx = section->GetChildIndex(s);
                section->DetachChild(idx);
                target->AddChild(s);
            }
            int idx = section->GetChildIndex(measure);
            section->DetachChild(idx);
            target->AddChild(measure); // add <measure> to sub-element
        }

        ++iter;
    }
    CreateExpansion(section);
    m_sections.clear();

    // The top staffGrp cannot remain empty - add at least one staffDef
    if (staffGrp->GetChildCount() == 0) {
        StaffDef *staffDef = new StaffDef();
        staffDef->SetN(1);
        staffDef->SetLines(5);
        staffGrp->AddChild(staffDef);
    }

    // finalize document
    m_doc->ExpandExpansions();
    m_doc->ConvertToPageBasedDoc();
    m_doc->ConvertMarkupDoc();

    // clean up stacks
    if (!m_beamspanStack.empty()) {
        LogWarning("MusicXML import: There are %d beamspans left without ending", m_beamspanStack.size());
        m_beamspanStack.clear();
    }

    if (!m_tieStack.empty()) {
        LogWarning("MusicXML import: There are %d ties left open", m_tieStack.size());
        m_tieStack.clear();
    }
    if (!m_slurStack.empty()) { // There are slurs left open
        for (auto iter : m_slurStack) {
            LogWarning("MusicXML import: slur %d from measure %d could not be ended", iter.second.m_number,
                iter.second.m_measureCount + 1);
        }
        m_slurStack.clear();
    }
    if (!m_slurStopStack.empty()) { // There are slurs ends without opening
        for (auto iter : m_slurStopStack) {
            LogWarning("MusicXML import: slur ending for element '%s' could not be "
                       "matched to a start element",
                iter.first->GetID().c_str());
        }
        m_slurStopStack.clear();
    }
    if (!m_glissStack.empty()) {
        for (Gliss *gliss : m_glissStack) {
            LogWarning("MusicXML import: gliss for '%s' could not be closed", gliss->GetID().c_str());
        }
        m_glissStack.clear();
    }
    if (!m_trillStack.empty()) { // open trills without ending
        for (auto iter : m_trillStack) {
            LogWarning("MusicXML import: trill extender for '%s' could not be ended", iter.first->GetID().c_str());
        }
        m_trillStack.clear();
    }

    return true;
}

// vibe-coded on Claude AI using prompt:
//
// in C++, write a concise function to parse a string of comma separated ints with optional spaces into a list (array or
// vector) of ints
//
// verified at https://onlinegdb.com/blxCanxpAW
std::list<int> parseInts(const std::string &str)
{
    std::list<int> result;
    std::stringstream ss(str);
    int num;
    while (ss >> num) {
        result.push_back(num);
        if (ss.peek() == ',') ss.ignore();
    }
    return result;
}

void MusicXmlInput::CreateExpansion(Section *section)
{
    assert(section);

    Expansion *expansion = new Expansion();
    section->InsertChild(expansion, 0);

    // iterate on sections to create expansion
    // prepopulate the labels map because there are forward jumps (tocoda)
    bool jumpBack = false;
    auto iter = m_sections.begin();
    auto rptIter = iter;
    auto secIter = iter;
    auto endIter = iter;
    std::map<std::string, decltype(iter)> labels;
    for (auto it = m_sections.begin(); it != m_sections.end(); ++it) {
        if (!it->first.m_label.empty()) {
            labels.insert({ it->first.m_label, it });
        }
    }
    while (iter != m_sections.end()) {
        // increment visited count
        iter->first.m_visited++;

        // remember this repeat start
        if (iter->first.m_repeatStart) rptIter = iter;

        // handle section
        if (iter->first.m_classId == SECTION) {
            // add the section
            std::string ref = "#" + iter->first.m_target->GetID();
            expansion->GetPlistInterface()->AddRefAllowDuplicate(ref);

            // repeat the sections, beginning with the repeat start
            int times = (jumpBack && !iter->first.m_repeatInfo.m_afterJump) ? 1 : iter->first.m_repeatInfo.m_times;
            for (int t = 2; t <= times; ++t) {
                for (auto it = rptIter; it != std::next(iter); ++it) {
                    std::string ref = "#" + it->first.m_target->GetID();
                    expansion->GetPlistInterface()->AddRefAllowDuplicate(ref);
                }
            }

            // remember last section
            secIter = endIter = iter++;
        }
        // ending
        else {
            // gather all endings, by creating a map from ending number to ending iterator
            std::map<int, decltype(iter)> endings;
            auto begIter = iter;
            std::optional<decltype(iter)> rptNestedIter;
            while (iter != m_sections.end() && iter->first.m_classId == ENDING) {
                for (auto i : parseInts(iter->first.m_endingInfo.m_number)) {
                    endings.insert({ i, iter });
                }
                endIter = iter++;

                // remember a nested repeat start
                if (endIter != begIter && endIter->first.m_repeatStart) rptNestedIter = endIter;

                // increment visited count of subsequent sections
                if (endIter != begIter) endIter->first.m_visited++;
            }

            // when jumping back, keep only last ending
            if (jumpBack && endings.size() > 0) {
                endings.erase(endings.begin(), std::prev(endings.end()));
                endIter = endings.begin()->second;
            }

            // the map is automatically sorted by key (ending number), so just add them to expansion in the same order
            // skip section first time because it was already added in the SECTION block
            for (auto ending = endings.begin(); ending != endings.end(); ++ending) {
                if (ending != endings.begin()) {
                    for (auto it = rptIter; it != std::next(secIter); ++it) {
                        std::string ref = "#" + it->first.m_target->GetID();
                        expansion->GetPlistInterface()->AddRefAllowDuplicate(ref);
                    }
                }
                std::string endref = "#" + ending->second->first.m_target->GetID();
                expansion->GetPlistInterface()->AddRefAllowDuplicate(endref);
            }

            // set the repetition to the (latest) nested one
            if (rptNestedIter) rptIter = *rptNestedIter;
        }

        // fine
        if (jumpBack && endIter->first.m_fineInfo.m_fine) {
            break;
        }

        // dacapo
        if (endIter->first.m_jumpInfo.m_jump == musicxml::JumpInfo::DACAPO
            && endIter->first.m_jumpInfo.m_times.end()
                != std::find(endIter->first.m_jumpInfo.m_times.begin(), endIter->first.m_jumpInfo.m_times.end(),
                    endIter->first.m_visited)) {
            iter = m_sections.begin();
            jumpBack = true;
        }

        // dalsegno / tocoda
        if ((endIter->first.m_jumpInfo.m_jump == musicxml::JumpInfo::DALSEGNO
                || endIter->first.m_jumpInfo.m_jump == musicxml::JumpInfo::TOCODA)
            && endIter->first.m_jumpInfo.m_times.end()
                != std::find(endIter->first.m_jumpInfo.m_times.begin(), endIter->first.m_jumpInfo.m_times.end(),
                    endIter->first.m_visited)) {
            if (!labels.contains(endIter->first.m_jumpInfo.m_label)) {
                LogWarning(
                    "MusicXML import: Segno/Coda label '%s' not found", endIter->first.m_jumpInfo.m_label.c_str());
            }
            else {
                iter = labels.at(endIter->first.m_jumpInfo.m_label);
                jumpBack = endIter->first.m_jumpInfo.m_jump == musicxml::JumpInfo::DALSEGNO;
            }
        }
    }
}

void MusicXmlInput::ReadMusicXmlTitle(pugi::xml_node root)
{
    assert(root);
    pugi::xpath_node workTitle = root.select_node("/score-partwise/work/work-title");
    pugi::xpath_node movementTitle = root.select_node("/score-partwise/movement-title");
    pugi::xpath_node workNumber = root.select_node("/score-partwise/work/work-number");
    pugi::xpath_node movementNumber = root.select_node("/score-partwise/movement-number");
    pugi::xml_node meiHead = m_doc->m_header.append_child("meiHead");

    // <fileDesc> /////////////
    pugi::xml_node fileDesc = meiHead.append_child("fileDesc");
    pugi::xml_node titleStmt = fileDesc.append_child("titleStmt");
    pugi::xml_node meiTitle = titleStmt.append_child("title");
    if (movementTitle)
        meiTitle.text().set(movementTitle.node().text().as_string());
    else if (workTitle)
        meiTitle.text().set(workTitle.node().text().as_string());

    if (movementNumber) {
        pugi::xml_node meiSubtitle = titleStmt.append_child("title");
        meiSubtitle.text().set(movementNumber.node().text().as_string());
        meiSubtitle.append_attribute("type").set_value("subordinate");
    }
    else if (workNumber) {
        pugi::xml_node meiSubtitle = titleStmt.append_child("title");
        meiSubtitle.text().set(workNumber.node().text().as_string());
        meiSubtitle.append_attribute("type").set_value("subordinate");
    }

    pugi::xml_node pubStmt = fileDesc.append_child("pubStmt");

    pugi::xml_node respStmt = titleStmt.append_child("respStmt");

    pugi::xpath_node_set creators = root.select_nodes("/score-partwise/identification/creator");
    for (pugi::xpath_node_set::const_iterator it = creators.begin(); it != creators.end(); ++it) {
        pugi::xpath_node creator = *it;
        pugi::xml_node persName = respStmt.append_child("persName");
        persName.text().set(creator.node().text().as_string());
        persName.append_attribute("role").set_value(creator.node().attribute("type").as_string());
    }

    pugi::xpath_node_set dateSet = root.select_nodes("/score-partwise/identification/encoding/encoding-date");
    for (pugi::xpath_node_set::const_iterator it = dateSet.begin(); it != dateSet.end(); ++it) {
        pugi::xpath_node encodingDate = *it;
        pugi::xml_node date = pubStmt.append_child("date");
        date.text().set(encodingDate.node().text().as_string());
        date.append_attribute("isodate").set_value(encodingDate.node().text().as_string());
        date.append_attribute("type").set_value(encodingDate.node().name());
    }

    // Convert rights into availability
    pugi::xpath_node_set rightsSet = root.select_nodes("/score-partwise/identification/rights");
    if (!rightsSet.empty()) {
        pugi::xml_node availability = pubStmt.append_child("availability");
        for (pugi::xpath_node_set::const_iterator it = rightsSet.begin(); it != rightsSet.end(); ++it) {
            pugi::xpath_node rights = *it;
            availability.append_child("distributor").text().set(rights.node().text().as_string());
        }
    }

    pugi::xml_node encodingDesc = meiHead.append_child("encodingDesc");
    pugi::xml_node appInfo = encodingDesc.append_child("appInfo");
    pugi::xml_node app = appInfo.append_child("application");
    pugi::xml_node appName = app.append_child("name");
    appName.text().set("Verovio");
    pugi::xml_node appText = app.append_child("p");
    appText.text().set("Transcoded from MusicXML");

    if (!m_doc->GetOptions()->m_removeIds.GetValue()) {
        this->GenerateID(meiHead);
        this->GenerateID(fileDesc);
        this->GenerateID(titleStmt);
        this->GenerateID(pubStmt);
        this->GenerateID(encodingDesc);
        this->GenerateID(appInfo);
        this->GenerateID(app);
        this->GenerateID(appName);
        this->GenerateID(appText);
    }

    // isodate and version
    time_t t = time(0); // get time now
    struct tm *now = localtime(&t);
    std::string dateStr = StringFormat("%d-%02d-%02dT%02d:%02d:%02d", now->tm_year + 1900, now->tm_mon + 1,
        now->tm_mday, now->tm_hour, now->tm_min, now->tm_sec);
    app.append_attribute("isodate").set_value(dateStr.c_str());
    app.append_attribute("version").set_value(GetVersion().c_str());
}

short int MusicXmlInput::ReadMusicXmlPartAttributesAsStaffDef(
    pugi::xml_node node, StaffGrp *staffGrp, const short int staffOffset)
{
    assert(node);
    assert(staffGrp);

    // First get the number of staves in the part
    short int nbStaves = 1;
    pugi::xpath_node staves = node.select_node("attributes[1]/staves");
    if (staves) {
        nbStaves = staves.node().text().as_int();
    }
    if (nbStaves > 1) {
        if (m_label) staffGrp->AddChild(m_label);
        if (m_labelAbbr) staffGrp->AddChild(m_labelAbbr);
        if (m_instrdef) staffGrp->AddChild(m_instrdef);
        m_label = NULL;
        m_labelAbbr = NULL;
        m_instrdef = NULL;
    }

    bool attributesRead = false;
    for (pugi::xml_node child : node) {

        // We read all attribute elements until we reach something else
        // barline, direction, print, and sound elements may be present
        // Anything before the first attributes (e.g., a grace note) is skipped
        if (!IsElement(child, "attributes") && !IsElement(child, "barline") && !IsElement(child, "direction")
            && !IsElement(child, "print") && !IsElement(child, "sound")) {
            if (attributesRead) break;
            continue;
        }

        // we do not want to read it again, just change the name
        if (IsElement(child, "attributes")) {
            child.set_name("mei-read");
            attributesRead = true;
        }
        else {
            continue;
        }

        std::string xpath;
        // Create as many staffDef
        for (int i = 0; i < nbStaves; ++i) {
            // Find or create the staffDef
            AttNIntegerComparison comparisonStaffDef(STAFFDEF, i + 1 + staffOffset);
            StaffDef *staffDef = vrv_cast<StaffDef *>(staffGrp->FindDescendantByComparison(&comparisonStaffDef, 1));
            if (!staffDef) {
                staffDef = new StaffDef();
                staffDef->SetN(i + 1 + staffOffset);
                if (nbStaves == 1) {
                    staffDef->SetID(staffGrp->GetID());
                    if (m_label) staffDef->AddChild(m_label);
                    if (m_labelAbbr) staffDef->AddChild(m_labelAbbr);
                    if (m_instrdef) staffDef->AddChild(m_instrdef);
                    m_label = NULL;
                    m_labelAbbr = NULL;
                    m_instrdef = NULL;
                }
                staffGrp->AddChild(staffDef);
                // set initial octave shift
                m_octDis.push_back(0);
            }

            // clef sign - first look if we have a clef-sign with the corresponding staff @number
            std::string xpath = StringFormat("clef[@number='%d']", i + 1);
            pugi::xpath_node clef = child.select_node(xpath.c_str());
            // if not, look at a common one
            if (!clef) {
                clef = child.select_node("clef[not(@number)]");
                if (nbStaves > 1) clef.node().remove_attribute("id");
            }
            Clef *meiClef = ConvertClef(clef.node());
            if (meiClef) {
                staffDef->AddChild(meiClef);
                // if TAB assume guitar tablature until we examine <staff-details>, if any
                if (meiClef->GetShape() == CLEFSHAPE_TAB) staffDef->SetNotationtype(NOTATIONTYPE_tab_guitar);
            }

            // key sig
            xpath = StringFormat("key[@number='%d']", i + 1);
            pugi::xpath_node key = child.select_node(xpath.c_str());
            if (!key) {
                key = child.select_node("key[not(@number)]");
                if (nbStaves > 1) key.node().remove_attribute("id");
            }
            if (key) {
                KeySig *meiKey = ConvertKey(key.node());
                staffDef->AddChild(meiKey);
                m_keyAlteredPitches[staffDef->GetN()] = ConvertKeyAlteredPitches(key.node());
                if (staffDef->GetNotationtype() == NOTATIONTYPE_tab_guitar) meiKey->IsAttribute(true);
            }

            // staff details
            pugi::xpath_node staffDetails;
            xpath = StringFormat("staff-details[@number='%d']", i + 1);
            staffDetails = child.select_node(xpath.c_str());
            if (!staffDetails) {
                staffDetails = child.select_node("staff-details[not(@number)]");
            }
            short int staffLines = staffDetails.node().select_node("staff-lines").node().text().as_int();
            if (staffLines) {
                staffDef->SetLines(staffLines);
            }
            else if (!staffDef->HasLines()) {
                staffDef->SetLines(5);
            }
            std::string scaleStr = staffDetails.node().select_node("staff-size").node().text().as_string();
            if (!scaleStr.empty()) {
                staffDef->SetScale(staffDef->AttScalable::StrToPercent(scaleStr + "%"));
            }
            // Tablature?
            if (staffDetails.node().child("staff-tuning") || (staffDef->GetNotationtype() == NOTATIONTYPE_tab_guitar)) {
                // tablature type.  MusicXML does not support German tablature.
                if (HasAttributeWithValue(staffDetails.node(), "show-frets", "letters")) {
                    staffDef->SetNotationtype(NOTATIONTYPE_tab_lute_french);
                }
                else {
                    // Frets are notated with numbers.
                    // Italian tablature if the top staff line has a lower pitch than the bottom line
                    // else guitar tablature.
                    pugi::xml_node topLine = staffDetails.node().find_child_by_attribute(
                        "staff-tuning", "line", std::to_string(staffLines).c_str());
                    pugi::xml_node botLine = staffDetails.node().find_child_by_attribute("staff-tuning", "line", "1");
                    if (topLine && botLine
                        && PitchToMidi(topLine.child("tuning-step").text().as_string(),
                               topLine.child("tuning-alter").text().as_int(),
                               topLine.child("tuning-octave").text().as_int())
                            < PitchToMidi(botLine.child("tuning-step").text().as_string(),
                                botLine.child("tuning-alter").text().as_int(),
                                botLine.child("tuning-octave").text().as_int())) {
                        staffDef->SetNotationtype(NOTATIONTYPE_tab_lute_italian);
                    }
                    else {
                        staffDef->SetNotationtype(NOTATIONTYPE_tab_guitar);
                    }
                }

                // MusicXML specifies the tuning of the staff rather than the instrument,
                // but this will at least give the tuning of some of the courses.
                // For French tablature MusicXML ought to allow zero and negative values
                // of @line to give the tuning for diapasons: 0 => 7, -1 => 8 etc.  But it doesn't.
                // However, we can add the tuning of diapasons as we encounter them in <note>s.
                Tuning *tuning = new Tuning();
                staffDef->AddChild(tuning);

                for (pugi::xml_node staffTuning : staffDetails.node().children("staff-tuning")) {
                    Course *courseTuning = new Course();
                    tuning->AddChild(courseTuning);

                    const int line = staffTuning.attribute("line").as_int();
                    const std::string stepStr = staffTuning.child("tuning-step").text().as_string();
                    const int alterNum = staffTuning.child("tuning-alter").text().as_int();
                    const int octaveNum = staffTuning.child("tuning-octave").text().as_int();

                    if (staffDef->GetNotationtype() == NOTATIONTYPE_tab_lute_italian) {
                        // Italian tablature, line 1 is course 1
                        courseTuning->SetN(std::to_string(line));
                    }
                    else {
                        // guitar and French tablature, line 1 is course = staffLines (typically 6)
                        courseTuning->SetN(std::to_string(staffLines - line + 1));
                    }
                    courseTuning->SetPname(ConvertStepToPitchName(stepStr));
                    courseTuning->SetOct(octaveNum);

                    if (alterNum != 0) {
                        static_assert(
                            static_cast<int>(ACCIDENTAL_WRITTEN_f) == static_cast<int>(ACCIDENTAL_GESTURAL_f));
                        static_assert(
                            static_cast<int>(ACCIDENTAL_WRITTEN_s) == static_cast<int>(ACCIDENTAL_GESTURAL_s));
                        courseTuning->SetAccid(static_cast<data_ACCIDENTAL_WRITTEN>(ConvertAlterToAccid(alterNum)));
                    }
                }
            }

            // time
            pugi::xpath_node time;
            xpath = StringFormat("time[@number='%d']", i + 1);
            time = child.select_node(xpath.c_str());
            if (!time) {
                time = child.select_node("time[not(@number)]");
                if (nbStaves > 1) time.node().remove_attribute("id");
            }
            if (time) {
                this->ReadMusicXMLMeterSig(time.node(), staffDef);
            }
            // add it if necessary

            // transpose
            pugi::xpath_node transpose;
            xpath = StringFormat("transpose[@number='%d']", i + 1);
            transpose = child.select_node(xpath.c_str());
            if (!transpose) {
                transpose = child.select_node("transpose");
            }
            if (transpose) {
                staffDef->SetTransDiat(transpose.node().child("diatonic").text().as_int());
                staffDef->SetTransSemi(transpose.node().child("chromatic").text().as_int());
                if (transpose.node().child("octave-change")) {
                    staffDef->SetTransDiat(transpose.node().child("chromatic").text().as_int()
                        + 7 * transpose.node().child("octave-change").text().as_int());
                    staffDef->SetTransSemi(transpose.node().child("chromatic").text().as_int()
                        + 12 * transpose.node().child("octave-change").text().as_int());
                }
            }
            // ppq
            pugi::xpath_node divisions = child.select_node("divisions");
            if (divisions) {
                m_ppq = divisions.node().text().as_int();
                staffDef->SetPpq(m_ppq);
            }
            // measure style
            pugi::xpath_node measureSlash = child.select_node("measure-style/slash");
            if (measureSlash) {
                m_slash = (HasAttributeWithValue(measureSlash.node(), "type", "start")) ? true : false;
            }
        }
    }

    return nbStaves;
}

void MusicXmlInput::ReadMusicXMLMeterSig(const pugi::xml_node &time, Object *parent)
{
    const bool invisible = HasAttributeWithValue(time, "print-object", "no");
    if ((time.select_nodes("beats").size() > 1) || time.select_node("interchangeable")) {
        MeterSigGrp *meterSigGrp = new MeterSigGrp();
        if (time.attribute("id")) {
            meterSigGrp->SetID(time.attribute("id").as_string());
        }
        pugi::xpath_node interchangeable = time.select_node("interchangeable");
        meterSigGrp->SetFunc(interchangeable ? meterSigGrpLog_FUNC_interchanging : meterSigGrpLog_FUNC_mixed);

        std::tie(m_meterCount, m_meterUnit) = this->GetMeterSigGrpValues(time, meterSigGrp);
        if (interchangeable) {
            std::tie(std::ignore, std::ignore) = this->GetMeterSigGrpValues(interchangeable.node(), meterSigGrp);
        }
        if (invisible) {
            meterSigGrp->SetVisible(BOOLEAN_false);
        }
        parent->AddChild(meterSigGrp);
    }
    else {
        MeterSig *meterSig = new MeterSig();
        if (time.attribute("id")) {
            meterSig->SetID(time.attribute("id").as_string());
        }
        const std::string symbol = time.attribute("symbol").as_string();
        if (!symbol.empty()) {
            if (symbol == "cut" || symbol == "common") {
                meterSig->SetSym(meterSig->AttMeterSigVis::StrToMetersign(symbol.c_str()));
            }
            else if (symbol == "single-number") {
                meterSig->SetForm(METERFORM_num);
            }
            else {
                meterSig->SetForm(METERFORM_norm);
            }
        }
        pugi::xml_node beats = time.child("beats");
        pugi::xml_node beatType = time.child("beat-type");
        if (beats) {
            std::tie(m_meterCount, m_meterSign)
                = meterSig->AttMeterSigLog::StrToMetercountPair(beats.text().as_string());
            meterSig->SetCount({ m_meterCount, m_meterSign });
            m_meterUnit = beatType.text().as_int();
            meterSig->SetUnit(m_meterUnit);
        }
        else if (time.child("senza-misura")) {
            if (time.child("senza-misura").text()) {
                meterSig->SetSym(METERSIGN_open);
            }
            else {
                meterSig->SetVisible(BOOLEAN_false);
            }
        }
        if (invisible) {
            meterSig->SetVisible(BOOLEAN_false);
        }
        parent->AddChild(meterSig);
    }
}

bool MusicXmlInput::ReadMusicXmlPart(pugi::xml_node node, Section *section, short int nbStaves, short int staffOffset)
{
    assert(node);
    assert(section);

    m_openFigures.clear();
    m_noteStaffDef = NULL;
    pugi::xpath_node_set measures = node.select_nodes("measure");
    if (measures.size() == 0) {
        LogWarning("MusicXML import: No measure to load");
        return false;
    }

    int i = 0;
    for (pugi::xpath_node_set::const_iterator it = measures.begin(); it != measures.end(); ++it) {
        pugi::xpath_node xmlMeasure = *it;
        if (!IsMultirestMeasure(i)) {
            Measure *measure = new Measure();
            m_measureCounts[measure] = i;
            this->ReadMusicXmlMeasure(xmlMeasure.node(), section, measure, nbStaves, staffOffset, i);
            if (const auto rest = m_multiRests.find(i); rest != m_multiRests.end()) {
                const int last = std::min(rest->second, static_cast<int>(measures.size()) - 1);
                if (last > i) measure->SetSourceMeasureCount(last - i + 1);
            }
            // Add the measure to the system - if already there from a previous part we'll just merge the content
            this->AddMeasure(section, measure, i);
        }
        else {
            // Handle barline parsing for the multirests (where barline would be defined in last measure of the mRest)
            // If this is last measure, find starting measure of the mRest (based on the Id) and add barline to it
            auto lastElementIter = std::find_if(m_multiRests.begin(), m_multiRests.end(),
                [i](const std::pair<int, int> &elem) { return i == elem.second; });
            if (lastElementIter != m_multiRests.end()) {
                auto measureIter = std::find_if(m_measureCounts.begin(), m_measureCounts.end(),
                    [lastElementIter](
                        const std::pair<Measure *, int> &elem) { return lastElementIter->first == elem.second; });
                if (measureIter != m_measureCounts.end()) {
                    for (auto it = xmlMeasure.node().begin(); it != xmlMeasure.node().end(); ++it) {
                        if (IsElement(*it, "barline")) {
                            this->ReadMusicXmlBarLine(*it, measureIter->first);
                        }
                    }
                }
            }
        }
        ++i;
    }

    // clean up part specific stacks
    if (!m_openDashesStack.empty()) { // open dashes without ending
        for (auto iter : m_openDashesStack) {
            LogWarning(
                "MusicXML import: dashes/extender lines for '%s' could not be closed", iter.first->GetID().c_str());
        }
        m_openDashesStack.clear();
    }
    if (!m_bracketStack.empty()) { // open brackets without ending
        for (auto iter : m_bracketStack) {
            LogWarning("MusicXML import: bracketSpan for '%s' could not be closed", iter.first->GetID().c_str());
        }
        m_bracketStack.clear();
    }
    if (!m_hairpinStack.empty()) {
        LogWarning("MusicXML import: There are %d hairpins left open", m_hairpinStack.size());
        m_hairpinStack.clear();
    }

    return false;
}

bool MusicXmlInput::ReadMusicXmlMeasure(
    pugi::xml_node node, Section *section, Measure *measure, short int nbStaves, const short int staffOffset, int index)
{
    assert(node);
    assert(measure);

    const std::string measureNum = node.attribute("number").as_string();
    if (node.attribute("id")) measure->SetID(node.attribute("id").as_string());
    if (measure != NULL) measure->SetN(measureNum);

    // The measure's justifiable width, in tenths (vu = tenths / 5); see Measure::GetEncodedJustifiableWidth
    const double width = node.attribute("width").as_double();
    if ((width > 0.0) && std::isfinite(width)) {
        data_MEASUREMENTUNSIGNED measureWidth;
        measureWidth.SetVu(width / 5.0);
        measure->SetWidth(measureWidth);
    }

    bool implicit = node.attribute("implicit").as_bool();
    if (implicit) {
        MNum *mNum = new MNum();
        // An empty mNum means that we like to render this measure number as blank.
        measure->AddChild(mNum);
    }

    pugi::xml_node attributes = node.child("attributes");
    for (int i = 0; i < nbStaves; ++i) {
        // the staff @n must take into account the staffOffset
        Staff *staff = new Staff();
        staff->SetN(i + 1 + staffOffset);
        std::string xpath = StringFormat("staff-details[@number='%d']", i + 1);
        pugi::xpath_node staffDetails = attributes.select_node(xpath.c_str());
        if (!staffDetails) staffDetails = attributes.select_node("staff-details[not(@number)]");
        staff->SetVisible(this->ConvertWordToBool(staffDetails.node().attribute("print-object").value()));
        measure->AddChild(staff);
        // layers will be added in SelectLayer
    }

    // Normally the stack should be empty
    // LogDebug("Measure %s", node.attribute("number").as_string());
    // assert(m_elementStack.empty());
    m_elementStackMap.erase(m_elementStackMap.begin(), m_elementStackMap.end());

    // reset measure time
    m_durTotal = 0;

    // reset clef changed flag
    m_clefChanged = 0;

    // A MusicXML backup changes the time cursor. It need not coincide with a staff change.
    // Insert a multi-rest once per declared staff, whether written here or inherited from a prior part.
    const auto addMultiRests = [&](int length, const std::string &symbols) {
        for (int n = 1; n <= nbStaves; ++n) {
            MultiRest *multiRest = new MultiRest;
            if (symbols == "no")
                multiRest->SetBlock(BOOLEAN_true);
            else if (symbols == "yes")
                multiRest->SetBlock(BOOLEAN_false);
            multiRest->SetNum(length);
            this->AddLayerElement(SelectLayer(n, measure), multiRest);
        }
    };
    const auto inherited = m_multiRests.find(index);
    const pugi::xml_node multiRestNode = node.select_node("attributes/measure-style/multiple-rest").node();
    const bool useInherited = !multiRestNode && inherited != m_multiRests.end();
    if (useInherited) addMultiRests(inherited->second - index + 1, "");

    // read the content of the measure
    for (pugi::xml_node child : node) {
        if (multiRestNode && child == multiRestNode.parent().parent()) {
            const int length = multiRestNode.text().as_int();
            addMultiRests(length, multiRestNode.attribute("use-symbols").as_string());
            m_multiRests[index] = index + length - 1;
            this->ReadMusicXmlAttributes(child, section, measure);
            break;
        }
        if (useInherited) continue;
        if (IsElement(child, "attributes")) {
            this->ReadMusicXmlAttributes(child, section, measure);
        }
        else if (IsElement(child, "backup")) {
            this->ReadMusicXmlBackup(child, measure, measureNum);
        }
        else if (IsElement(child, "barline")) {
            this->ReadMusicXmlBarLine(child, measure);
        }
        else if (IsElement(child, "direction")) {
            this->ReadMusicXmlDirection(child, measure, measureNum, staffOffset, section);
        }
        else if (IsElement(child, "sound")) {
            this->ReadMusicXmlSound(child, measure, section);
        }
        else if (IsElement(child, "figured-bass")) {
            this->ReadMusicXmlFigures(child, measure);
        }
        else if (IsElement(child, "forward")) {
            this->ReadMusicXmlForward(child, measure, measureNum);
        }
        else if (IsElement(child, "harmony")) {
            this->ReadMusicXmlHarmony(child, measure, staffOffset);
        }
        else if (IsElement(child, "note")) {
            this->ReadMusicXmlNote(child, measure, staffOffset, section);
        }
        else if (IsElement(child, "print")) {
            // Folio: breaks and keeps come from the first part read (part-list order), whose measures make the
            // section's; upstream read the first <part> in the document, wherever it is in the part list
            if (staffOffset == 0) {
                this->ReadMusicXmlPrint(child, section, measure);
            }
            // Folio: system and staff distances are read from every part
            this->ReadMusicXmlPrintLayout(child, index, nbStaves, staffOffset);
            if (m_doc->GetOptions()->m_instrumentChanges.GetValue()) {
                this->ReadPartDisplay(child, measure, staffOffset + 1, nbStaves > 1);
            }
        }
    }

    // set metcon to false for pickup measures
    int measureTotal = m_ppq * 4;
    for (const int &num : m_meterCount) measureTotal *= num;
    measureTotal /= m_meterUnit;
    if (m_durTotal && m_durTotal != measureTotal) {
        measure->SetMetcon(BOOLEAN_false);
    }

    this->MatchTies(true);
    if (!m_tieStack.empty()) this->MatchTies(false);
    for (auto openTie : m_tieStack) {
        openTie.m_note->SetScoreTimeOnset(-1); // make scoreTimeOnset small for next measure
    }

    // clear stop stacks after each measure
    m_hairpinStopStack.clear();
    m_tieStopStack.clear();

    for (Object *staff : measure->GetChildren()) {
        if (!staff->Is(STAFF)) {
            continue;
        }
        assert(staff);
        if (staff->GetChildCount() == 0) { // add a default layer, if staff completely empty at the end of a measure.
            Layer *emptyLayer = new Layer();
            emptyLayer->AddChild(new MSpace());
            staff->AddChild(emptyLayer);
        }
    }

    // clear arpeggio stack so no other notes may be added.
    if (!m_ArpeggioStack.empty()) m_ArpeggioStack.clear();

    // clear prevLayer
    m_prevLayer = NULL;

    // clear current layer
    m_isLayerInitialized = false;
    m_currentLayer = NULL;

    return true;
}

void MusicXmlInput::MatchTies(bool matchLayers)
{
    // match open ties with close ties
    std::vector<musicxml::OpenTie>::iterator iter = m_tieStack.begin();
    while (iter != m_tieStack.end()) {
        bool tieMatched = false;
        std::vector<musicxml::CloseTie>::iterator jter;
        for (jter = m_tieStopStack.begin(); jter != m_tieStopStack.end(); ++jter) {
            // Match a tie stop to the same pitch or TAB position, with start note earlier than end note,
            // and with earliest end note.
            if (this->MatchTieNotes(iter->m_note, jter->m_note)
                && (iter->m_note->GetScoreTimeOnset() < jter->m_note->GetScoreTimeOnset())
                && (!matchLayers || (iter->m_layerNum == jter->m_layerNum))) {
                iter->m_tie->SetEndid("#" + jter->m_note->GetID());
                // Folio: the deferred stop's relative-x and relative-y move the end (endho, endvo)
                this->SetSpanEndOffsets(iter->m_tie, jter->m_node);
                tieMatched = true;
                break;
            }
        }
        if (tieMatched) {
            iter = m_tieStack.erase(iter);
            m_tieStopStack.erase(jter);
        }
        else {
            ++iter;
        }
    }
}

void MusicXmlInput::ReadMusicXmlAttributes(pugi::xml_node node, Section *section, Measure *measure)
{
    assert(node);
    assert(section);
    assert(measure);
    bool divisionChange = false;

    // check for changes in divisions
    pugi::xml_node divisions = node.child("divisions");
    if (divisions) {
        // we'll only convert this to MEI if it actually changes
        divisionChange = (m_ppq != divisions.text().as_int());
        m_ppq = divisions.text().as_int();
    }

    // read clef changes as MEI clef and add them to the stack
    for (pugi::xml_node clef : node.children("clef")) {
        // check if we have a staff number
        short int staffNum = clef.attribute("number").as_int();
        staffNum = (staffNum < 1) ? 1 : staffNum;
        Staff *staff = vrv_cast<Staff *>(measure->GetChild(staffNum - 1, STAFF));
        assert(staff);
        Clef *meiClef = ConvertClef(clef);
        if (meiClef) {
            // Remember the divisions here. By the time the clef queue is processed another
            // part may have changed divisions. Keep barline changes in the preceding measure.
            if (m_doc->GetOptions()->m_markFixes.GetValue() && m_durTotal > 0 && m_ppq > 0
                && measure->GetChildCount(STAFF) > 1) {
                meiClef->SetChangeTime(Fraction(m_durTotal, m_ppq) * Fraction(DURATION_4));
            }
            const bool afterBarline = clef.attribute("after-barline").as_bool();
            m_clefChangeQueue.push_back(musicxml::ClefChange(
                m_measureCounts.at(measure), staff, m_currentLayer, meiClef, m_durTotal, afterBarline));
            m_clefChanged++;
        }
    }

    // keep track of the pitches altered by key changes, a key without number applies to all staves
    for (pugi::xml_node keyNode : node.children("key")) {
        const int keyStaffNum = keyNode.attribute("number").as_int();
        for (int i = 0; i < measure->GetChildCount(STAFF); ++i) {
            if ((keyStaffNum > 0) && (keyStaffNum != i + 1)) continue;
            Staff *staff = vrv_cast<Staff *>(measure->GetChild(i, STAFF));
            assert(staff);
            m_keyAlteredPitches[staff->GetN()] = ConvertKeyAlteredPitches(keyNode);
        }
    }

    // key and time change
    pugi::xml_node key = node.child("key");
    pugi::xml_node time = node.child("time");

    // Folio: the initial keys were read into the opening staffDefs. Save each later change until we have
    // read all the parts. A numbered key overrides a key for the whole part on its own staff.
    const bool partKeys = m_doc->GetOptions()->m_partKeys.GetValue();
    if (partKeys && key && !node.select_node("preceding-sibling::attributes/key")) {
        auto &byStaff = m_writtenKeys[m_measureCounts.at(measure)].m_byStaff;
        for (int i = 0; i < measure->GetChildCount(STAFF); ++i) {
            const Staff *staff = vrv_cast<const Staff *>(measure->GetChild(i, STAFF));
            assert(staff);
            pugi::xml_node selected;
            for (const pugi::xml_node &candidate : node.children("key")) {
                const int number = candidate.attribute("number").as_int();
                if (number == i + 1) {
                    selected = candidate;
                    break;
                }
                if (!number && !selected) selected = candidate;
            }
            if (selected) byStaff[staff->GetN()] = selected;
        }
    }

    // Keep the first part's scoreDef, including its meter and divisions, when the keys agree.
    if ((key || time || divisionChange) && node.select_node("ancestor::part[not(preceding-sibling::part)]")
        && !node.select_node("preceding-sibling::attributes/key")) {
        ScoreDef *scoreDef = GetOrCreateLastScoreDef(section);
        assert(scoreDef);
        if (key) {
            KeySig *meiKey = ConvertKey(key);
            scoreDef->AddChild(meiKey);
            if (partKeys) m_writtenKeys[m_measureCounts.at(measure)].m_scoreDef = scoreDef;
        }

        if (time) {
            this->ReadMusicXMLMeterSig(time, scoreDef);
        }

        if (divisions) {
            scoreDef->SetPpq(divisions.text().as_int());
        }
    }
    else if (time && node.select_node("ancestor::part[(preceding-sibling::part)]")) {
        m_meterUnit = time.child("beat-type").text().as_int();
    }

    pugi::xpath_node measureRepeat = node.select_node("measure-style/measure-repeat");
    pugi::xpath_node measureSlash = node.select_node("measure-style/slash");
    if (measureRepeat) {
        m_mRpt = (HasAttributeWithValue(measureRepeat.node(), "type", "start")) ? true : false;
    }
    if (measureSlash) {
        m_slash = (HasAttributeWithValue(measureSlash.node(), "type", "start")) ? true : false;
    }
}

void MusicXmlInput::InsertWrittenKeys(Section *section, int staffCount)
{
    for (const auto &[index, change] : m_writtenKeys) {
        if (change.m_byStaff.empty()) continue;
        const pugi::xml_node first = change.m_byStaff.begin()->second;
        const auto sameKey = [first](const auto &entry) {
            const pugi::xml_node key = entry.second;
            if (first == key) return true;
            // Nontraditional keys can have several steps and accidentals. Keep them on their own staves.
            return first.child("fifths") && key.child("fifths")
                && first.child("fifths").text().as_int() == key.child("fifths").text().as_int()
                && std::strcmp(first.child_value("mode"), key.child_value("mode")) == 0
                && std::strcmp(first.child_value("cancel"), key.child_value("cancel")) == 0
                && std::strcmp(first.attribute("print-object").value(), key.attribute("print-object").value()) == 0;
        };
        ScoreDef *scoreDef = change.m_scoreDef;
        if (scoreDef && (static_cast<int>(change.m_byStaff.size()) == staffCount)
            && std::all_of(change.m_byStaff.begin(), change.m_byStaff.end(), sameKey)) {
            continue;
        }
        if (!scoreDef) {
            // A later part can be the only one that changes key. Locate the bar by position, not printed number.
            Measure *measure = this->FindMeasureByCount(index);
            if (!measure || (measure->GetParent() != section)) continue;
            scoreDef = new ScoreDef();
            section->InsertBefore(measure, scoreDef);
        }
        else if (Object *common = scoreDef->GetFirst(KEYSIG)) {
            scoreDef->DeleteChild(common);
        }
        StaffGrp *staffGrp = new StaffGrp();
        std::set<std::string> ids;
        for (const auto &[staffNumber, key] : change.m_byStaff) {
            StaffDef *staffDef = new StaffDef();
            staffDef->SetN(staffNumber);
            KeySig *sig = ConvertKey(key);
            // One MusicXML key can apply to two piano staves. Only the first copy keeps its XML id.
            if (key.attribute("id") && !ids.insert(sig->GetID()).second) sig->ResetID();
            staffDef->AddChild(sig);
            staffGrp->AddChild(staffDef);
        }
        scoreDef->AddChild(staffGrp);
    }
    m_writtenKeys.clear();
}

void MusicXmlInput::ReadMusicXmlBackup(pugi::xml_node node, Measure *measure, const std::string &measureNum)
{
    assert(node);
    assert(measure);

    m_durTotal -= node.child("duration").text().as_int();

    m_isLayerInitialized = false;
}

void MusicXmlInput::ReadMusicXmlBarLine(pugi::xml_node node, Measure *measure)
{
    assert(node);
    assert(measure);

    Staff *staff = vrv_cast<Staff *>(measure->GetFirst(STAFF));
    assert(staff);

    const std::string barStyle = node.child("bar-style").text().as_string();
    pugi::xpath_node repeat = node.select_node("repeat");
    int repeatTimes = 1;
    bool repeatAfterJump = false;
    if (repeat) {
        repeatTimes = repeat.node().attribute("times").as_int(2);
        repeatAfterJump = repeat.node().attribute("after-jump").as_bool(false);
    }
    if (!barStyle.empty()) {
        data_BARRENDITION barRendition = ConvertStyleToRend(barStyle, repeat);
        if (HasAttributeWithValue(node, "location", "left")) {
            measure->SetLeft(barRendition);
        }
        else if (HasAttributeWithValue(node, "location", "middle")) {
            BarLine *barLine = new BarLine();
            barLine->SetColor(node.child("bar-style").attribute("color").as_string());
            barLine->SetForm(barRendition);
            Layer *layer = SelectLayer(node, measure);
            this->AddLayerElement(layer, barLine);
        }
        else {
            measure->SetRight(barRendition);
            if (barStyle == "short" || barStyle == "tick") {
                measure->SetBarLen(4);
                if (barStyle == "short") {
                    measure->SetBarPlace(2);
                }
                else {
                    // bar.place counts in note order (high values are vertically higher).
                    measure->SetBarPlace(6);
                }
            }
        }
    }
    if (barStyle.empty() && repeat) { // add repeat information, also when bar-style is not provided
        if (HasAttributeWithValue(node, "location", "left")) {
            measure->SetLeft(BARRENDITION_rptstart);
        }
        else if (HasAttributeWithValue(node, "location", "middle")) {
            LogWarning("MusicXML import: Unsupported barline location 'middle' in %s", measure->GetN().c_str());
        }
        else {
            measure->SetRight(BARRENDITION_rptend);
        }
    }

    // start or end section
    if (measure->GetLeft() == BARRENDITION_rptstart) {
        if (!m_sectionStart || !m_sectionStart->m_repeatStart) m_sectionStart = musicxml::SectionInfo(true);
    }
    if (measure->GetRight() == BARRENDITION_rptend) {
        m_sectionStop = musicxml::SectionInfo(musicxml::RepeatInfo(repeatTimes, repeatAfterJump));
    }

    // parse endings (prima volta, seconda volta...)
    pugi::xml_node ending = node.child("ending");
    if (ending) {
        std::string endingNumber = ending.attribute("number").as_string();
        std::string endingType = ending.attribute("type").as_string();
        std::string endingText = ending.text().as_string();
        if (endingType == "start") {
            // check for corresponding stop points
            std::string xpath = StringFormat("following::ending[@number='%s'][@type != 'start']", endingNumber.c_str());
            pugi::xpath_node endingEnd = node.select_node(xpath.c_str());
            if (endingEnd) {
                if (!m_sectionStart) m_sectionStart = musicxml::SectionInfo();
                m_sectionStart->merge(musicxml::EndingInfo(endingNumber, endingType, endingText));
            }
        }
        else if (endingType == "stop" || endingType == "discontinue") {
            if (m_sections.empty()) {
                LogWarning("MusicXML import: Dangling ending tag skipped");
            }
            else {
                if (!m_sectionStop) m_sectionStop = musicxml::SectionInfo();
                m_sectionStop->merge(musicxml::EndingInfo(endingNumber, endingType, endingText));
            }
        }
    }

    // fermatas
    short int fermataCounter = 0;
    for (pugi::xml_node xmlFermata : node.children("fermata")) {
        ++fermataCounter;
        Fermata *fermata = new Fermata();
        m_controlElements.push_back({ m_measureCounts.at(measure), fermata });
        if (HasAttributeWithValue(node, "location", "left")) {
            fermata->SetTstamp(0);
        }
        else if (HasAttributeWithValue(node, "location", "middle")) {
            LogWarning("MusicXML import: Unsupported barline location 'middle'");
        }
        else {
            fermata->SetTstamp((double)(m_durTotal) * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0);
        }
        if (xmlFermata.attribute("id")) fermata->SetID(xmlFermata.attribute("id").as_string());

        if (fermataCounter < 2) {
            fermata->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
        }
        else {
            Staff *lastStaff = vrv_cast<Staff *>(measure->GetLast());
            assert(lastStaff);
            fermata->SetStaff(lastStaff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(lastStaff->GetN())));
        }

        this->ShapeFermata(fermata, xmlFermata);
    }
}

void MusicXmlInput::ReadMusicXmlDirection(
    pugi::xml_node node, Measure *measure, const std::string &measureNum, const short int staffOffset, Section *section)
{
    assert(node);
    assert(measure);

    const std::string placeStr = node.attribute("placement").as_string();
    const std::string directionId = node.attribute("id").as_string();

    const pugi::xml_node typeNode = node.child("direction-type");
    const pugi::xpath_node voice = node.select_node("voice");
    const int offset = node.child("offset").text().as_int();
    const pugi::xml_node staffNode = node.child("staff");
    const pugi::xml_node soundNode = node.child("sound");

    const double timeStamp = (double)(m_durTotal + offset) * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0;

    if (voice) m_prevLayer = SelectLayer(node, measure);

    // Bracket
    pugi::xml_node bracket = typeNode.child("bracket");
    if (bracket) {
        short int voiceNumber = bracket.attribute("number").as_int();
        voiceNumber = (voiceNumber < 1) ? 1 : voiceNumber;
        if (HasAttributeWithValue(bracket, "type", "stop")) {
            if (m_bracketStack.empty()) {
                // if this is empty, most likely we're dealing with an extender
            }
            else {
                const int measureDifference
                    = GetTstampMeasureOffset(m_bracketStack.front().second.m_lastMeasureCount, m_measureCounts.at(measure));
                m_bracketStack.front().first->SetLendsym(
                    this->ConvertLineEndSymbol(bracket.attribute("line-end").as_string()));
                if (measureDifference >= 0) {
                    m_bracketStack.front().first->SetTstamp2(std::pair<int, double>(measureDifference, timeStamp));
                }
                // Folio: the stop's relative-x moves the end of the line it closes (endho)
                this->SetLineEndOffsets(m_bracketStack.front().first, bracket);
                m_bracketStack.erase(m_bracketStack.begin());
            }
        }
        else {
            BracketSpan *bracketSpan = new BracketSpan();
            // Folio: a bracket that is not a stop gives its id; a stop's is not used, as it makes no element
            this->SetIDFromNode(bracketSpan, bracket);
            // Folio: and its offsets, as a line start's: relative-x moves the start (startho), relative-y the line (vo)
            this->SetLineStartOffsets(bracketSpan, bracket);
            musicxml::OpenSpanner openBracket(voiceNumber, m_measureCounts.at(measure));
            bracketSpan->SetColor(bracket.attribute("color").as_string());
            bracketSpan->SetLform(
                bracketSpan->AttLineRendBase::StrToLineform(bracket.attribute("line-type").as_string()));
            // Folio: with markFixes, a bracket with no line-type is solid, MusicXML's default (upstream sets no lform,
            // and a bracketSpan with none draws its hooks and no line), and it takes its direction's placement
            // (upstream: always above)
            if (m_doc->GetOptions()->m_markFixes.GetValue()) {
                if (!bracket.attribute("line-type")) bracketSpan->SetLform(LINEFORM_solid);
                bracketSpan->SetPlace(bracketSpan->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
            }
            bracketSpan->SetFunc(bracketSpanLog_FUNC_uspecified);
            bracketSpan->SetLstartsym(ConvertLineEndSymbol(bracket.attribute("line-end").as_string()));
            bracketSpan->SetTstamp(timeStamp);
            m_controlElements.push_back({ m_measureCounts.at(measure), bracketSpan });
            m_bracketStack.push_back({ bracketSpan, openBracket });
        }
    }

    // Match the staff assigned to the words or dynamic. MusicXML staff
    // numbers are local to a part, while the open-line stack uses score staves.
    const auto extenderStaff = [&]() -> int {
        if (!staffNode && m_prevLayer) return dynamic_cast<Staff *>(m_prevLayer->GetParent())->GetN();
        return staffOffset + std::max(1, staffNode.text().as_int());
    };

    // Dashes (to be connected with previous <dir> or <dynam> as @extender and @tstamp2 attribute
    pugi::xpath_node dashes = typeNode.select_node("bracket|dashes");
    if (dashes) {
        short int dashesNumber = dashes.node().attribute("number").as_int();
        dashesNumber = (dashesNumber < 1) ? 1 : dashesNumber;
        const int staffNum = extenderStaff();
        if (HasAttributeWithValue(dashes.node(), "type", "stop")) {
            std::vector<std::pair<ControlElement *, musicxml::OpenDashes>>::iterator iter = m_openDashesStack.begin();
            while (iter != m_openDashesStack.end()) {
                if (iter->second.m_dirN == dashesNumber && iter->second.m_staffNum == staffNum) {
                    const int measureDifference = GetTstampMeasureOffset(iter->second.m_measureCount, m_measureCounts.at(measure));
                    if (measureDifference >= 0) {
                        if (iter->first->Is(DYNAM))
                            dynamic_cast<Dynam *>(iter->first)
                                ->SetTstamp2(std::pair<int, double>(measureDifference, timeStamp));
                        if (iter->first->Is(DIR))
                            dynamic_cast<Dir *>(iter->first)
                                ->SetTstamp2(std::pair<int, double>(measureDifference, timeStamp));
                    }
                    // Folio: the stop's relative-x moves the end of the dashes it closes (the dir's or dynam's endho)
                    if (iter->first->HasInterface(INTERFACE_OFFSET_SPANNING)) {
                        this->SetLineEndOffsets(iter->first, dashes.node());
                    }
                    iter = m_openDashesStack.erase(iter);
                }
                else {
                    ++iter;
                }
            }
        }
        else if (std::strncmp(dashes.node().name(), "dashes", 6) == 0) {
            ControlElement *controlElement = NULL;
            // find last ControlElement of type dynam or dir and activate extender
            // this is bad MusicXML and shouldn't happen
            const int measureCount = m_measureCounts.at(measure);
            std::vector<std::pair<int, ControlElement *>>::reverse_iterator riter;
            for (riter = m_controlElements.rbegin(); riter != m_controlElements.rend(); ++riter) {
                if (riter->second->Is(DYNAM)) {
                    Dynam *dynam = dynamic_cast<Dynam *>(riter->second);
                    std::vector<int> staffAttr = dynam->GetStaff();
                    if (std::find(staffAttr.begin(), staffAttr.end(), staffNum) != staffAttr.end()
                        && dynam->GetPlace() == dynam->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str())
                        && riter->first == measureCount) {
                        dynam->SetExtender(BOOLEAN_true);
                        controlElement = dynam;
                        break;
                    }
                }
                else if (riter->second->Is(DIR)) {
                    Dir *dir = dynamic_cast<Dir *>(riter->second);
                    std::vector<int> staffAttr = dir->GetStaff();
                    if (std::find(staffAttr.begin(), staffAttr.end(), staffNum) != staffAttr.end()
                        && dir->GetPlace() == dir->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str())
                        && riter->first == measureCount) {
                        dir->SetExtender(BOOLEAN_true);
                        controlElement = dir;
                        break;
                    }
                }
            }
            if (controlElement) {
                musicxml::OpenDashes openDashes(dashesNumber, staffNum, m_measureCounts.at(measure));
                m_openDashesStack.push_back({ controlElement, openDashes });
            }
            else {
                LogInfo("MusicXmlImport: dashes could not be matched to <dir> or <dynam> in measure %s.",
                    measureNum.c_str());
            }
        }
    }

    pugi::xpath_node_set words = node.select_nodes("direction-type/words");
    const bool containsWords = !words.empty();
    bool containsDynamics
        = !node.select_node("direction-type/dynamics").node().empty() || soundNode.attribute("dynamics");
    bool containsTempo = !node.select_node("direction-type/metronome").node().empty() || soundNode.attribute("tempo");

    // Directive
    int defaultY = 0; // y position attribute, only for directives and dynamics
    if (containsWords && !containsTempo && !containsDynamics) {
        pugi::xpath_node_set words
            = node.select_nodes("direction-type/*[self::words or self::symbol or self::coda or self::segno]");
        defaultY = words.first().node().attribute("default-y").as_int();
        defaultY = defaultY * 10; // Folio: relative-y is an offset (vo), so it is left out of the vgrp key
        std::string wordStr = words.first().node().text().as_string();
        if (wordStr.rfind("cresc", 0) == 0 || wordStr.rfind("dim", 0) == 0 || wordStr.rfind("decresc", 0) == 0) {
            containsDynamics = true;
        }
        else {
            Dir *dir = new Dir();
            this->SetIDFromNodes(dir, words);
            this->SetOffsetsFromNodes(dir, words);
            if (words.size() == 1) {
                dir->SetLang(words.first().node().attribute("xml:lang").as_string());
            }
            dir->SetPlace(dir->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
            dir->SetTstamp(timeStamp);
            dir->SetType(soundNode.first_attribute().name());
            if (staffNode) {
                dir->SetStaff(dir->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(staffNode.text().as_int() + staffOffset)));
            }
            else if (m_prevLayer) {
                dir->SetStaff(dir->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(dynamic_cast<Staff *>(m_prevLayer->GetParent())->GetN())));
            }
            else {
                dir->SetStaff(dir->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(1 + staffOffset)));
            }

            this->TextRendition(words, dir);
            if (defaultY) {
                defaultY = (defaultY < 0) ? std::abs(defaultY) : defaultY + 2000;
                dir->SetVgrp(defaultY);
            }
            m_controlElements.push_back({ m_measureCounts.at(measure), dir });
            m_dirStack.push_back(dir);

            pugi::xpath_node extender = (words.end() - 1)->parent().next_sibling("direction-type").first_child();
            if (!strcmp(extender.node().name(), "bracket") || !strcmp(extender.node().name(), "dashes")) {
                short int extNumber = extender.node().attribute("number").as_int();
                extNumber = (extNumber < 1) ? 1 : extNumber;
                dir->SetExtender(BOOLEAN_true);
                if (std::strncmp(extender.node().name(), "bracket", 7) == 0) {
                    dir->SetLform(
                        dir->AttLineRendBase::StrToLineform(extender.node().attribute("line-type").as_string()));
                }
                else {
                    dir->SetLform(LINEFORM_dashed);
                }
                musicxml::OpenDashes openDashes(extNumber, extenderStaff(), m_measureCounts.at(measure));
                m_openDashesStack.push_back({ dir, openDashes });
            }
        }
    }

    // Coda & Segno
    pugi::xpath_node xmlJump = typeNode.select_node("coda|segno");
    if (xmlJump && !containsWords) {
        RepeatMark *mark = new RepeatMark();
        mark->SetPlace(mark->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
        mark->SetTstamp(timeStamp);
        mark->SetFunc(ConvertJumpType(xmlJump.node().name()));
        mark->SetStaff(mark->AttStaffIdent::StrToXsdPositiveIntegerList("1"));
        if (xmlJump.node().attribute("smufl")) {
            mark->SetGlyphAuth("smufl");
            mark->SetGlyphName(xmlJump.node().attribute("smufl").as_string());
        }
        this->SetIDFromNode(mark, xmlJump.node());
        this->SetOffsetsFromNode(mark, xmlJump.node());
        m_controlElements.push_back({ m_measureCounts.at(measure), mark });
    }

    // Dynamics
    if (containsDynamics) {
        pugi::xpath_node_set dynamics = node.select_nodes(
            containsWords ? "direction-type/dynamics|direction-type/words" : "direction-type/dynamics");

        dynamics.sort();

        Dynam *dynam = new Dynam();
        this->SetIDFromNodes(dynam, dynamics);
        this->SetOffsetsFromNodes(dynam, dynamics);
        dynam->SetPlace(dynam->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
        dynam->SetTstamp(timeStamp);
        if (staffNode) {
            dynam->SetStaff(dynam->AttStaffIdent::StrToXsdPositiveIntegerList(
                std::to_string(staffNode.text().as_int() + staffOffset)));
        }
        else if (m_prevLayer) {
            dynam->SetStaff(dynam->AttStaffIdent::StrToXsdPositiveIntegerList(
                std::to_string(dynamic_cast<Staff *>(m_prevLayer->GetParent())->GetN())));
        }
        else {
            dynam->SetStaff(dynam->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(1 + staffOffset)));
        }

        if (soundNode) {
            const float dynamics = soundNode.attribute("dynamics").as_float(-1.0);
            if (dynamics >= 0.0) {
                dynam->SetVal(ConvertDynamicsToMidiVal(dynamics));
            }
        }

        this->TextRendition(dynamics, dynam);
        if (defaultY == 0) {
            defaultY = dynamics.first().node().attribute("default-y").as_int();
            defaultY = defaultY * 10; // Folio: relative-y is an offset (vo), not part of the vgrp key
        }
        // parse the default_y attribute and transform to vgrp value, to vertically align dynamics and directives
        defaultY = (defaultY < 0) ? std::abs(defaultY) : defaultY + 2000;
        dynam->SetVgrp(defaultY);
        m_controlElements.push_back({ m_measureCounts.at(measure), dynam });
        m_dynamStack.push_back(dynam);

        if (!dynamics.empty()) {
            pugi::xpath_node extender = (dynamics.end() - 1)->parent().next_sibling("direction-type").first_child();
            if (!strcmp(extender.node().name(), "bracket") || !strcmp(extender.node().name(), "dashes")) {
                short int extNumber = extender.node().attribute("number").as_int();
                extNumber = (extNumber < 1) ? 1 : extNumber;
                dynam->SetExtender(BOOLEAN_true);
                if (std::strncmp(extender.node().name(), "bracket", 7) == 0) {
                    dynam->SetLform(
                        dynam->AttLineRendBase::StrToLineform(extender.node().attribute("line-type").as_string()));
                }
                else {
                    dynam->SetLform(LINEFORM_dashed);
                }
                musicxml::OpenDashes openDashes(extNumber, extenderStaff(), m_measureCounts.at(measure));
                m_openDashesStack.push_back({ dynam, openDashes });
            }
        }
    }

    // Hairpins
    pugi::xpath_node_set wedges = node.select_nodes("direction-type/wedge");
    for (pugi::xpath_node_set::const_iterator wedge = wedges.begin(); wedge != wedges.end(); ++wedge) {
        short int hairpinNumber = wedge->node().attribute("number").as_int();
        hairpinNumber = (hairpinNumber < 1) ? 1 : hairpinNumber;
        bool matchedWedge = false;
        if (HasAttributeWithValue(wedge->node(), "type", "stop")) {
            // match wedge type=stop to open hairpin
            std::vector<std::pair<Hairpin *, musicxml::OpenSpanner>>::iterator iter;
            for (iter = m_hairpinStack.begin(); iter != m_hairpinStack.end(); ++iter) {
                if (iter->second.m_dirN == hairpinNumber) {
                    const int measureDifference = GetTstampMeasureOffset(iter->second.m_lastMeasureCount, m_measureCounts.at(measure));
                    if (measureDifference >= 0) {
                        iter->first->SetTstamp2(std::pair<int, double>(measureDifference, timeStamp));
                    }
                    if (wedge->node().attribute("niente")) {
                        iter->first->SetNiente(ConvertWordToBool(wedge->node().attribute("niente").as_string()));
                    }
                    if (iter->first->GetForm() == hairpinLog_FORM_cres) {
                        if (wedge->node().attribute("spread")) {
                            data_MEASUREMENTSIGNED opening;
                            opening.SetVu(wedge->node().attribute("spread").as_double() / 5);
                            iter->first->SetOpening(opening);
                        }
                    }
                    this->SetHairpinEndOffsets(iter->first, wedge->node());
                    matchedWedge = true;
                    m_hairpinStack.erase(iter);
                    break;
                }
            }
            if (!matchedWedge) {
                m_hairpinStopStack.push_back(std::tuple<int, double, musicxml::OpenSpanner, pugi::xml_node>(
                    0, timeStamp, musicxml::OpenSpanner(hairpinNumber, m_measureCounts.at(measure)), wedge->node()));
            }
        }
        else {
            Hairpin *hairpin = new Hairpin();
            musicxml::OpenSpanner openHairpin(hairpinNumber, m_measureCounts.at(measure));
            if (HasAttributeWithValue(wedge->node(), "type", "crescendo")) {
                hairpin->SetForm(hairpinLog_FORM_cres);
            }
            else if (HasAttributeWithValue(wedge->node(), "type", "diminuendo")) {
                hairpin->SetForm(hairpinLog_FORM_dim);
                if (wedge->node().attribute("spread")) {
                    data_MEASUREMENTSIGNED opening;
                    opening.SetVu(wedge->node().attribute("spread").as_double() / 5);
                    hairpin->SetOpening(opening);
                }
            }
            else {
                delete hairpin;
                return;
            }
            hairpin->SetLform(
                hairpin->AttLineRendBase::StrToLineform(wedge->node().attribute("line-type").as_string()));
            if (wedge->node().attribute("niente")) {
                hairpin->SetNiente(ConvertWordToBool(wedge->node().attribute("niente").as_string()));
            }
            hairpin->SetColor(wedge->node().attribute("color").as_string());
            hairpin->SetPlace(hairpin->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
            hairpin->SetTstamp(timeStamp);
            this->SetIDFromNode(hairpin, wedge->node());
            this->SetHairpinStartOffsets(hairpin, wedge->node());
            if (staffNode) {
                hairpin->SetStaff(hairpin->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(staffNode.text().as_int() + staffOffset)));
            }
            else if (m_prevLayer) {
                hairpin->SetStaff(hairpin->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(dynamic_cast<Staff *>(m_prevLayer->GetParent())->GetN())));
            }
            else {
                hairpin->SetStaff(hairpin->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(1 + staffOffset)));
            }
            int defaultY = wedge->node().attribute("default-y").as_int();
            defaultY = defaultY * 10; // Folio: relative-y is an offset (vo), not part of the vgrp key
            // parse the default_y attribute and transform to vgrp value, to vertically align hairpins
            defaultY = (defaultY < 0) ? std::abs(defaultY) : defaultY + 2000;
            hairpin->SetVgrp(defaultY);
            // match new hairpin to existing hairpin stop
            for (auto iter = m_hairpinStopStack.begin(); iter != m_hairpinStopStack.end(); ++iter) {
                const int measureDifference = GetTstampMeasureOffset(m_measureCounts.at(measure), std::get<2>(*iter).m_lastMeasureCount);
                if ((std::get<2>(*iter).m_dirN == hairpinNumber) && (measureDifference == 0)) {
                    if (measureDifference >= 0) {
                        hairpin->SetTstamp2(std::pair<int, double>(measureDifference, std::get<1>(*iter)));
                        m_controlElements.push_back({ m_measureCounts.at(measure), hairpin });
                    }
                    this->SetHairpinEndOffsets(hairpin, std::get<3>(*iter));
                    matchedWedge = true;
                    m_hairpinStopStack.erase(iter);
                    break;
                }
            }
            if (!matchedWedge) {
                m_controlElements.push_back({ m_measureCounts.at(measure), hairpin });
                m_hairpinStack.push_back({ hairpin, openHairpin });
            }
        }
    }

    // Ottava
    pugi::xml_node xmlShift = typeNode.child("octave-shift");
    if (xmlShift) {
        const short int staffNum = (!staffNode) ? 1 : staffNode.text().as_int() + staffOffset;
        if (HasAttributeWithValue(xmlShift, "type", "stop")) {
            m_octDis[staffNum] = 0;
            for (auto iter = m_controlElements.begin(); iter != m_controlElements.end(); ++iter) {
                if (iter->second->Is(OCTAVE)) {
                    Octave *octave = dynamic_cast<Octave *>(iter->second);
                    if (octave->HasEndid()) continue;
                    std::vector<int> staffAttr = octave->GetStaff();
                    // Folio: the stop's relative-x moves the end of every line it closes (endho)
                    if (std::find(staffAttr.begin(), staffAttr.end(), staffNum) != staffAttr.end()) {
                        octave->SetEndid(m_ID);
                        this->SetLineEndOffsets(octave, xmlShift);
                    }
                    else if (xmlShift.attribute("number").as_string() == octave->GetN()) {
                        octave->SetEndid(m_ID);
                        this->SetLineEndOffsets(octave, xmlShift);
                    }
                    else {
                        LogWarning("MusicXML import: octave for '%s' could not be closed", octave->GetID().c_str());
                    }
                }
            }
            // Folio: with markFixes, each octave the stop has just closed (its endid set above, as without the option)
            // ends where the stop is written, in time; DisplaceOctavesByTime replaces that endid
            if (m_doc->GetOptions()->m_markFixes.GetValue()) {
                for (musicxml::OctaveSpan &span : m_octaveSpans) {
                    if (!span.m_stop && span.m_octave->HasEndid()) span.m_stop = this->GetTimePosition(measure);
                }
            }
        }
        else {
            Octave *octave = new Octave();
            // Folio: an octave shift that is not a stop gives its id; a stop's is not used, as it makes no element
            this->SetIDFromNode(octave, xmlShift);
            // Folio: and its offsets, as a line start's: relative-x moves the start (startho), relative-y the line (vo)
            this->SetLineStartOffsets(octave, xmlShift);
            octave->SetColor(xmlShift.attribute("color").as_string());
            octave->SetDisPlace(octave->AttOctaveDisplacement::StrToStaffrelBasic(placeStr.c_str()));
            octave->SetN(xmlShift.attribute("number").as_string());
            const short int octDisNum = xmlShift.attribute("size") ? xmlShift.attribute("size").as_int() : 8;
            octave->SetDis(octave->AttOctaveDisplacement::StrToOctaveDis(std::to_string(octDisNum)));
            m_octDis[staffNum] = (octDisNum + 2) / 8;
            if (HasAttributeWithValue(xmlShift, "type", "up")) {
                octave->SetDisPlace(STAFFREL_basic_below);
                m_octDis[staffNum] *= -1;
            }
            else {
                octave->SetDisPlace(STAFFREL_basic_above);
            }
            m_controlElements.push_back({ m_measureCounts.at(measure), octave });
            m_octaveStack.push_back(octave);
            // Folio: with markFixes, it displaces the notes of its staff from where it is written, in time
            if (m_doc->GetOptions()->m_markFixes.GetValue()) {
                m_octaveSpans.push_back(musicxml::OctaveSpan(
                    octave, staffNum, staffOffset, m_octDis[staffNum], this->GetTimePosition(measure)));
            }
        }
    }

    // Pedal
    // Folio: with markFixes, the first <pedal> in any of the direction's direction-types, as the words are read, so a
    // pedal written after <words> is read (upstream reads the first direction-type only)
    pugi::xml_node xmlPedal = m_doc->GetOptions()->m_markFixes.GetValue()
        ? node.select_node("direction-type/pedal").node()
        : typeNode.child("pedal");
    if (xmlPedal) {
        std::string pedalType = xmlPedal.attribute("type").as_string();
        bool pedalLine = xmlPedal.attribute("line").as_bool();
        if (pedalType != "continue") {
            Pedal *pedal = new Pedal();
            // Folio: every pedal made gives its own id, a stop's included (a stop is a pedal of its own)
            this->SetIDFromNode(pedal, xmlPedal);
            // Folio: a pedal drawn as a sign takes its offsets. A line pedal's start gives the line its start offsets:
            // relative-x its startho (its start, and a pedline's sign with it: View::DrawPedal) and relative-y its vo
            // (the whole line). A line pedal that is not a start draws no line: it keeps its relative-x as its own ho,
            // which PreparePedalsFunctor gives the line it ends as that line's endho, and its relative-y is not read
            if (!pedalLine) {
                this->SetOffsetsFromNode(pedal, xmlPedal);
            }
            else if ((pedalType == "start") || (pedalType == "sostenuto")) {
                this->SetLineStartOffsets(pedal, xmlPedal);
            }
            else if ((pedalType == "stop") || (pedalType == "change")) {
                data_MEASUREMENTSIGNED pedalHo;
                if (this->ReadTenths(xmlPedal, "relative-x", pedalHo)) pedal->SetHo(pedalHo);
            }
            pedal->SetColor(xmlPedal.attribute("color").as_string());
            // pedal->SetN(xmlPedal.attribute("number").as_string());
            if (!placeStr.empty()) pedal->SetPlace(pedal->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
            pedal->SetDir(ConvertPedalTypeToDir(pedalType));
            if (pedalLine) {
                // Folio: with markFixes, a line with its sign takes the pedline form, Ped. and then the line
                // (upstream does not read sign, and draws the line alone)
                const bool pedalSign = xmlPedal.attribute("sign").as_bool();
                const bool markFixes = m_doc->GetOptions()->m_markFixes.GetValue();
                pedal->SetForm((pedalSign && markFixes) ? PEDALSTYLE_pedline : PEDALSTYLE_line);
            }
            if (xmlPedal.attribute("abbreviated")) {
                pedal->SetGlyphAuth("smufl");
                AttModule::SetExternalsymbols(pedal, "glyph.num", "U+E651");
            }
            if (pedalType == "sostenuto") {
                pedal->SetFunc("sostenuto");
                if (xmlPedal.attribute("abbreviated")) {
                    pedal->SetGlyphAuth("smufl");
                    AttModule::SetExternalsymbols(pedal, "glyph.num", "U+E65A");
                }
            }
            if (staffNode) {
                pedal->SetStaff(pedal->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(staffNode.text().as_int() + staffOffset)));
            }
            else if (m_prevLayer) {
                pedal->SetStaff(pedal->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(dynamic_cast<Staff *>(m_prevLayer->GetParent())->GetN())));
            }
            else {
                pedal->SetStaff(pedal->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(1 + staffOffset)));
            }
            pedal->SetTstamp(timeStamp);
            if (pedalType == "stop") pedal->SetTstamp(timeStamp - 0.1);
            int defaultY = xmlPedal.attribute("default-y").as_int();
            defaultY = defaultY * 10; // Folio: relative-y is not part of the vgrp key, as for dynamics
            // parse the default_y attribute and transform to vgrp value, to vertically align pedal starts and stops
            defaultY = (defaultY < 0) ? std::abs(defaultY) : defaultY + 2000;
            pedal->SetVgrp(defaultY);
            m_controlElements.push_back({ m_measureCounts.at(measure), pedal });
            m_pedalStack.push_back(pedal);
        }
    }

    // Principal voice
    pugi::xml_node lead = typeNode.child("principal-voice");
    if (lead) {
        short int voiceNumber = lead.attribute("number").as_int();
        voiceNumber = (voiceNumber < 1) ? 1 : voiceNumber;
        if (HasAttributeWithValue(lead, "type", "stop")) {
            // Folio: a stop with no open line (none started, or the one started already closed by a bracket stop) is
            // dropped; upstream reads the front of the empty list
            if (m_bracketStack.empty()) {
                LogWarning("MusicXML import: a principal-voice stop with no open line was dropped");
            }
            else {
                const int measureDifference
                    = GetTstampMeasureOffset(m_bracketStack.front().second.m_lastMeasureCount, m_measureCounts.at(measure));
                if (measureDifference >= 0) {
                    m_bracketStack.front().first->SetTstamp2(std::pair<int, double>(measureDifference, timeStamp));
                }
                // Folio: the stop's relative-x moves the end of the line it closes (endho)
                this->SetLineEndOffsets(m_bracketStack.front().first, lead);
                m_bracketStack.erase(m_bracketStack.begin());
            }
        }
        else {
            // std::string symbol = lead.node().attribute("symbol").as_string();
            BracketSpan *bracketSpan = new BracketSpan();
            // Folio: a principal-voice that is not a stop gives its id; a stop's is not used, as it makes no element
            this->SetIDFromNode(bracketSpan, lead);
            // Folio: and its offsets, as a line start's: relative-x moves the start (startho), relative-y the line (vo)
            this->SetLineStartOffsets(bracketSpan, lead);
            musicxml::OpenSpanner openBracket(voiceNumber, m_measureCounts.at(measure));
            bracketSpan->SetColor(lead.attribute("color").as_string());
            // Folio: with markFixes, it takes its direction's placement (upstream: always above)
            if (m_doc->GetOptions()->m_markFixes.GetValue()) {
                bracketSpan->SetPlace(bracketSpan->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
            }
            bracketSpan->SetFunc(bracketSpanLog_FUNC_analytical);
            bracketSpan->SetLstartsym(ConvertLineEndSymbol(lead.attribute("symbol").as_string()));
            bracketSpan->SetTstamp(timeStamp);
            bracketSpan->SetType("principal-voice");
            m_controlElements.push_back({ m_measureCounts.at(measure), bracketSpan });
            m_bracketStack.push_back({ bracketSpan, openBracket });
        }
    }

    // Rehearsal
    pugi::xml_node rehearsal = typeNode.child("rehearsal");
    if (rehearsal) {
        Reh *reh = new Reh();
        this->SetIDFromNode(reh, rehearsal);
        this->SetOffsetsFromNode(reh, rehearsal);
        reh->SetPlace(reh->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
        const std::string halign = rehearsal.attribute("halign").as_string();
        const std::string lang = rehearsal.attribute("xml:lang") ? rehearsal.attribute("xml:lang").as_string() : "it";
        const std::string textStr = GetContent(rehearsal);
        reh->SetColor(rehearsal.attribute("color").as_string());
        short int staffNum = staffNode.text().as_int() + staffOffset;
        staffNum = (staffNum < 1) ? 1 : staffNum;
        reh->SetStaff(reh->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(staffNum)));
        reh->SetLang(lang);
        Rend *rend = new Rend();
        rend->SetFontweight(rend->AttTypography::StrToFontweight(rehearsal.attribute("font-weight").as_string()));
        rend->SetHalign(rend->AttHorizontalAlign::StrToHorizontalalignment(halign));
        const std::string enclosure = rehearsal.attribute("enclosure").as_string();
        rend->SetRend(enclosure.empty() ? TEXTRENDITION_box : ConvertEnclosure(enclosure));
        Text *text = new Text();
        text->SetText(UTF8to32(textStr));
        rend->AddChild(text);
        reh->AddChild(rend);
        m_controlElements.push_back({ m_measureCounts.at(measure), reh });
    }

    // Tempo
    if (containsTempo) {
        Tempo *tempo = new Tempo();
        const pugi::xpath_node_set tempoNodes = node.select_nodes("direction-type/words|direction-type/metronome");
        this->SetIDFromNodes(tempo, tempoNodes);
        this->SetOffsetsFromNodes(tempo, tempoNodes);
        if (!words.empty()) {
            const std::string lang = words.first().node().attribute("xml:lang")
                ? words.first().node().attribute("xml:lang").as_string()
                : "it";
            tempo->SetLang(lang);
        }
        tempo->SetPlace(tempo->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
        if (words.size() != 0) TextRendition(words, tempo);
        pugi::xpath_node metronome = node.select_node("direction-type/metronome[not(@print-object='no')]");
        if (metronome) PrintMetronome(metronome.node(), tempo);
        if (soundNode.attribute("tempo")) {
            tempo->SetMidiBpm(soundNode.attribute("tempo").as_double());
        }
        tempo->SetTstamp(timeStamp);
        if (staffNode) {
            tempo->SetStaff(tempo->AttStaffIdent::StrToXsdPositiveIntegerList(
                std::to_string(staffNode.text().as_int() + staffOffset)));
        }
        m_controlElements.push_back({ m_measureCounts.at(measure), tempo });
        m_tempoStack.push_back(tempo);
    }

    // other cases
    if (!containsDynamics && !containsTempo && !containsWords && !xmlJump && !bracket && !lead && !xmlShift && !xmlPedal
        && wedges.empty() && !dashes && !rehearsal) {
        LogWarning("MusicXML import: Unsupported direction-type '%s'", typeNode.first_child().name());
    }

    // Sound
    pugi::xml_node xmlSound = node.child("sound");
    if (xmlSound) {
        ReadMusicXmlSound(xmlSound, measure, section);
    }
}

void MusicXmlInput::ReadMusicXmlFigures(pugi::xml_node node, Measure *measure)
{
    assert(node);
    assert(measure);

    if (HasAttributeWithValue(node, "print-object", "no")) return;

    std::vector<F *> figures;

    // MusicXML assigns a stack to the note following it. Empty figures still count for matching a stop
    // to its row. Keep a note-length duration on the start in case its voice never supplies a stop.
    const bool lines = m_doc->GetOptions()->m_markFixes.GetValue();
    const pugi::xml_node next = lines ? node.next_sibling("note") : pugi::xml_node();
    const int staff = next.child("staff").text().as_int(1);
    const std::string voice = next.child("voice").text().as_string("1");
    const int measureIndex = m_measureCounts.at(measure);
    const int start = m_durTotal + m_durFb;
    const double beatsPerTick = (double)m_meterUnit / (4.0 * std::max(1, m_ppq));
    int row = 0;
    const bool paren = node.attribute("parentheses").as_bool();

    // std::string textColor = node.attribute("color").as_string();
    // std::string textStyle = node.attribute("font-style").as_string();
    // std::string textWeight = node.attribute("font-weight").as_string();
    for (pugi::xml_node figure : node.children("figure")) {
        pugi::xml_node extend = figure.child("extend");
        const auto key = std::make_tuple(staff, voice, row++);
        if (lines) {
            auto open = m_openFigures.find(key);
            const bool stop = extend && HasAttributeWithValue(extend, "type", "stop");
            const bool continuation = extend && HasAttributeWithValue(extend, "type", "continue");
            if (open != m_openFigures.end()) {
                if (stop || continuation) {
                    const int measures = GetTstampMeasureOffset(open->second.second, measureIndex);
                    open->second.first->SetTstamp2({ measures, 1.0 + start * beatsPerTick });
                }
                if (!continuation) m_openFigures.erase(open);
            }
            if (!figure.child("prefix") && !figure.child("figure-number") && !figure.child("suffix")) continue;
        }
        std::string textStr;
        if (paren) textStr.append("(");
        textStr.append(ConvertFigureGlyph(figure.child("prefix").text().as_string()));
        textStr.append(figure.child("figure-number").text().as_string());
        textStr.append(ConvertFigureGlyph(figure.child("suffix").text().as_string()));
        if (paren) textStr.append(")");
        if (textStr.empty()) continue;
        F *f = new F();
        if (extend && !HasAttributeWithValue(extend, "type", "stop")) {
            f->SetExtender(BOOLEAN_true);
            if (lines && !HasAttributeWithValue(extend, "type", "continue")) {
                const int duration = node.child("duration").text().as_int(next.child("duration").text().as_int());
                // A start derived from Harm at measure end is too late for a stop in a later
                // measure. Record this beat while the start's divisions and meter are current.
                f->SetTstamp(1.0 + start * beatsPerTick);
                if (duration > 0) f->SetTstamp2({ 0, 1.0 + (start + duration) * beatsPerTick });
                m_openFigures[key] = { f, measureIndex };
            }
        }
        Text *text = new Text();
        text->SetText(UTF8to32(textStr));
        f->AddChild(text);
        figures.push_back(f);
    }
    if (figures.empty()) return;

    Harm *harm = new Harm();
    // Folio: the harm holding the figures takes the <figured-bass>'s id and offsets
    this->SetIDFromNode(harm, node);
    this->SetOffsetsFromNode(harm, node);
    Fb *fb = new Fb();
    for (F *fig : figures) {
        fb->AddChild(fig);
    }
    harm->AddChild(fb);
    harm->SetTstamp((double)(m_durTotal + m_durFb) * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0);
    m_durFb += node.child("duration").text().as_int();
    m_controlElements.push_back({ m_measureCounts.at(measure), harm });
    m_harmStack.push_back(harm);
    figures.clear();
}

void MusicXmlInput::ReadMusicXmlForward(pugi::xml_node node, Measure *measure, const std::string &measureNum)
{
    assert(node);
    assert(measure);

    m_durTotal += node.child("duration").text().as_int();
}

void MusicXmlInput::ReadMusicXmlHarmony(pugi::xml_node node, Measure *measure, const short int staffOffset)
{
    assert(node);
    assert(measure);

    int durOffset = 0;

    // root-step@text, when present, replaces the step in the displayed text. An empty value hides the root,
    // which is how the "none" kind (no chord) is expected to be encoded.
    pugi::xml_node rootStep = node.child("root").child("root-step");
    std::string harmText = rootStep.attribute("text") ? rootStep.attribute("text").as_string() : GetContent(rootStep);
    pugi::xpath_node alter = node.select_node("root/root-alter");
    if (!rootStep) {
        pugi::xml_node numeral = node.select_node("numeral/numeral-root").node();
        harmText = numeral.attribute("text") ? numeral.attribute("text").as_string() : numeral.text().as_string();
        alter = node.select_node("numeral/numeral-alter");
    }
    if (alter) harmText += ConvertAlterToSymbol(GetContent(alter.node()));
    pugi::xml_node kind = node.child("kind");
    if (kind) {
        if (HasAttributeWithValue(kind, "use-symbols", "yes")) {
            harmText = harmText + ConvertKindToSymbol(GetContent(kind));
        }
        else if (kind.attribute("text")) {
            harmText = harmText + kind.attribute("text").as_string();
        }
        else {
            harmText = harmText + ConvertKindToText(GetContent(kind));
        }
    }
    // Folio: with markFixes, a <degree print-object="no"> adds no text (upstream draws every degree)
    harmText += ConvertDegreeToText(node, m_doc->GetOptions()->m_markFixes.GetValue());
    pugi::xml_node bass = node.child("bass");
    if (bass) {
        harmText += "/";
        harmText += bass.child("bass-step").text().as_string()
            + ConvertAlterToSymbol(bass.child("bass-alter").text().as_string());
    }
    Harm *harm = new Harm();
    // Folio: the harm takes the <harmony>'s id and offsets
    this->SetIDFromNode(harm, node);
    this->SetOffsetsFromNode(harm, node);
    Text *text = new Text();
    text->SetText(UTF8to32(harmText));
    harm->SetPlace(harm->AttPlacementRelStaff::StrToStaffrel(node.attribute("placement").as_string()));
    harm->SetType(node.attribute("type").as_string());
    harm->AddChild(text);
    pugi::xml_node offset = node.child("offset");
    if (offset) durOffset = offset.text().as_int();
    harm->SetTstamp((double)(m_durTotal + durOffset) * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0);
    m_controlElements.push_back({ m_measureCounts.at(measure), harm });
    // Folio: with markFixes, a harmony with <staff> takes that staff of its part here, and does not wait for the next
    // note read (upstream gives every harmony that note's staff: another staff of the part, a staff of the next part
    // when no note follows in its own, or none when no note follows in the score)
    pugi::xml_node staffNode = node.child("staff");
    if (staffNode && m_doc->GetOptions()->m_markFixes.GetValue()) {
        harm->SetStaff(harm->AttStaffIdent::StrToXsdPositiveIntegerList(
            std::to_string(staffNode.text().as_int() + staffOffset)));
    }
    else {
        m_harmStack.push_back(harm);
    }
}

// MusicXML has shapes with no corresponding MEI head shape. Preserve the exact glyph as head.shape
// (a hex number), as for circle-x. Use written duration, including the base note of a chord.
static char32_t MusicXmlHeadGlyph(
    const Resources &resources, pugi::xml_node head, data_DURATION dur)
{
    if (const auto name = head.attribute("smufl")) {
        const char32_t code = resources.GetGlyphCode(name.value());
        if (code && resources.GetGlyph(code)) return code;
    }
    struct Heads {
        char32_t black;
        char32_t half;
        char32_t whole;
    };
    static const std::map<std::string, Heads> shapes = {
        { "square", { SMUFL_E0B9_noteheadSquareBlack, SMUFL_E0B8_noteheadSquareWhite, SMUFL_E0B8_noteheadSquareWhite } },
        { "triangle", { SMUFL_E0BE_noteheadTriangleUpBlack, SMUFL_E0BC_noteheadTriangleUpHalf,
                          SMUFL_E0BB_noteheadTriangleUpWhole } },
        { "inverted triangle", { SMUFL_E0C7_noteheadTriangleDownBlack, SMUFL_E0C5_noteheadTriangleDownHalf,
                                   SMUFL_E0C4_noteheadTriangleDownWhole } },
        { "circled", { SMUFL_E0E4_noteheadCircledBlack, SMUFL_E0E5_noteheadCircledHalf,
                         SMUFL_E0E6_noteheadCircledWhole } },
        { "cluster", { SMUFL_E127_noteheadClusterQuarter2nd, SMUFL_E126_noteheadClusterHalf2nd,
                         SMUFL_E125_noteheadClusterWhole2nd } }
    };
    const auto it = shapes.find(head.text().as_string());
    if (it == shapes.end()) return 0;
    const auto &glyphs = it->second;
    if (dur == DURATION_NONE) dur = DURATION_4;
    if (head.attribute("filled").as_bool(dur >= DURATION_4)) return glyphs.black;
    return (dur <= DURATION_1) ? glyphs.whole : glyphs.half;
}

void MusicXmlInput::ReadMusicXmlNote(
    pugi::xml_node node, Measure *measure, const short int staffOffset, Section *section)
{
    assert(node);
    assert(measure);

    Layer *layer = SelectLayer(node, measure);
    assert(layer);

    // If we just had a clef change, make sure it points to the correct layer
    if (m_clefChanged && !m_clefChangeQueue.empty()) {
        size_t limit = std::min(size_t(m_clefChanged), m_clefChangeQueue.size());
        auto endIt = m_clefChangeQueue.begin() + limit;
        // Adjust all clefs in the queue
        for (auto it = m_clefChangeQueue.begin(); it != endIt; ++it) {
            it->m_layer = layer;
        }
    }
    m_clefChanged = 0;

    m_prevLayer = layer;

    Staff *staff = vrv_cast<Staff *>(layer->GetFirstAncestor(STAFF));
    assert(staff);
    // The opening score definition is fixed while the part is read. Later signatures
    // are separate score definitions. A crossed note still uses the layer's staff.
    if (!m_noteStaffDef || m_noteStaffDef->GetN() != staff->GetN()) {
        AttNIntegerComparison cnc(STAFFDEF, staff->GetN());
        m_noteStaffDef = vrv_cast<StaffDef *>(m_doc->GetFirstScoreDef()->FindDescendantByComparison(&cnc));
    }
    StaffDef *staffDef = m_noteStaffDef;
    bool isTablature = false;

    if (staffDef) {
        const data_NOTATIONTYPE notationType = staffDef->GetNotationtype();
        isTablature = (notationType == NOTATIONTYPE_tab || notationType == NOTATIONTYPE_tab_guitar
            || notationType == NOTATIONTYPE_tab_lute_italian || notationType == NOTATIONTYPE_tab_lute_french
            || notationType == NOTATIONTYPE_tab_lute_german);
    }

    bool isChord = node.child("chord");

    // reset figured bass offset
    m_durFb = 0;

    LayerElement *element = NULL;
    Note *note = NULL;

    bool nextIsChord = false;
    Fraction onset = m_durTotal; // keep note onsets for later

    // for measure repeats add a single <mRpt> and return
    if (m_mRpt) {
        MRpt *mRpt = vrv_cast<MRpt *>(layer->GetFirst(MRPT));
        if (!mRpt) {
            mRpt = new MRpt();
            this->AddLayerElement(layer, mRpt);
        }
        return;
    }

    // Empty notations are by far the common case. Avoid parsing XPath expressions
    // for missing subtrees. A hidden <notations> can still carry a slur or tuplet.
    const bool hasNotations = node.child("notations");
    const pugi::xpath_node notations
        = hasNotations ? node.select_node("notations[not(@print-object='no')]") : pugi::xpath_node();
    const auto findNotation = [&notations](const char *path) {
        return notations ? notations.node().select_node(path) : pugi::xpath_node();
    };
    const auto allNotations = [&node, hasNotations](const char *path) {
        return hasNotations ? node.select_nodes(path) : pugi::xpath_node_set();
    };

    const bool cue = node.child("cue") || node.find_child_by_attribute("type", "size", "cue");
    pugi::xml_node grace = node.child("grace");

    // duration string and dots
    const std::string typeStr = node.child("type").text().as_string();
    int dots = 0;
    for (auto dot = node.child("dot"); dot; dot = dot.next_sibling("dot")) ++dots;

    short int tremSlashNum = -1;

    // MEI attach="pre" names the *preceding event*. MusicXML has no
    // separate after-grace type. Keep an explicit zero as an attachment
    // marker, and accept a final unslashed group at the end of a voice.
    bool endAfterGroup = false;
    if (grace && !isTablature) {
        const int voice = node.child("voice").text().as_int(1);
        const auto sameVoice = [voice](pugi::xml_node note) { return note.child("voice").text().as_int(1) == voice; };
        const auto attached = [&](pugi::xml_node current) {
            const auto mark = current.child("grace");
            if (!mark || mark.attribute("slash").as_bool() || mark.attribute("steal-time-following")
                || mark.attribute("make-time")) return false;
            const auto previous = mark.attribute("steal-time-previous");
            if (previous) return previous.as_double(-1.0) >= 0.0;
            for (auto next = current.next_sibling("note"); next; next = next.next_sibling("note")) {
                if (sameVoice(next) && !next.child("grace")) return false;
            }
            return true;
        };
        if (!isChord && !this->IsInStack(GRACEGRP, layer) && attached(node)) {
            auto prior = node.previous_sibling("note");
            while (prior && (!sameVoice(prior) || prior.child("grace"))) prior = prior.previous_sibling("note");
            if (prior && !prior.child("rest")) {
                auto *group = new GraceGrp();
                group->SetAttach(graceGrpLog_ATTACH_pre);
                const double percent = grace.attribute("steal-time-previous").as_double();
                if (percent > 0.0 && percent <= 100.0) group->SetGraceTime(percent);
                this->AddLayerElement(layer, group);
                m_elementStackMap.at(layer).push_back(group);
            }
        }
        if (this->IsInStack(GRACEGRP, layer)) {
            auto next = node.next_sibling("note");
            while (next && !sameVoice(next)) next = next.next_sibling("note");
            endAfterGroup = !next.child("chord") && !attached(next);
        }
    }

    const bool readBeamsAndTuplets = ReadMusicXmlBeamsAndTuplets(node, layer, isChord);

    // beam start
    bool beamStart = node.child("beam") && node.select_node("beam[@number='1'][text()='begin']");
    // tremolos
    pugi::xpath_node tremolo = findNotation("ornaments/tremolo");

    if (tremolo) {
        if (HasAttributeWithValue(tremolo.node(), "type", "start")) {
            if (!isChord) {
                FTrem *fTrem = new FTrem();
                this->SetMarkID(fTrem, node, tremolo.node());
                this->AddLayerElement(layer, fTrem);
                m_elementStackMap.at(layer).push_back(fTrem);
                int beamFloatNum = tremolo.node().text().as_int(); // number of floating beams
                int beamAttachedNum = 0; // number of attached beams
                while (beamStart && beamAttachedNum < 8) { // count number of (attached) beams, max 8
                    std::ostringstream o;
                    o << "beam[@number='" << ++beamAttachedNum + 1 << "'][text()='begin']";
                    beamStart = node.select_node(o.str().c_str());
                }
                fTrem->SetBeams(beamFloatNum + beamAttachedNum);
                fTrem->SetBeamsFloat(beamFloatNum);
            }
        }
        else if (!HasAttributeWithValue(tremolo.node(), "type", "stop")) {
            // this is default tremolo type in MusicXML
            tremSlashNum = tremolo.node().text().as_int();
            if (!isChord) {
                BTrem *bTrem = new BTrem();
                this->SetMarkID(bTrem, node, tremolo.node());
                this->AddLayerElement(layer, bTrem);
                m_elementStackMap.at(layer).push_back(bTrem);
                if (HasAttributeWithValue(tremolo.node(), "type", "unmeasured")) {
                    bTrem->SetForm(tremForm_FORM_unmeas);
                    tremSlashNum = 0;
                }
                else {
                    bTrem->SetForm(tremForm_FORM_meas);
                }
            }
        }
    }

    const std::string noteID = node.attribute("id").as_string();
    int duration = node.child("duration").text().as_int();
    const std::vector<LayerElement *> &stack = m_elementStackMap.at(layer);
    // A chord note after a rest at the start of a measure has no chord (or tabGrp) to join
    if (isChord && stack.empty()) {
        LogWarning("MusicXML import: Chord note without a chord starting point is ignored");
        return;
    }
    // In chords, make sure a note does not extend first note's duration.
    // See https://github.com/rism-digital/verovio/issues/4225
    if (isChord && duration && stack.back()->Is(CHORD)) {
        duration = std::min(duration, vrv_cast<Chord *>(stack.back())->GetDurPpq());
    }
    const int noteStaffNum = node.child("staff").text().as_int();
    // Staff the note is actually on (cross-staff aware), for control events anchored to this note
    const int notationStaffN = (noteStaffNum > 0) ? noteStaffNum + staffOffset : staff->GetN();
    const pugi::xml_node rest = node.child("rest");
    if (m_ppq < 0 && duration && !typeStr.empty()) {
        // if divisions are missing, try to calculate
        m_ppq = (double)duration * pow(2, ConvertTypeToDur(typeStr) - 2) / 4;
    }

    if (rest) {
        const std::string stepStr = rest.child("display-step").text().as_string();
        const std::string octaveStr = rest.child("display-octave").text().as_string();
        if (HasAttributeWithValue(node, "print-object", "no")) {
            Space *space = new Space();
            element = space;
            if (!typeStr.empty()) {
                space->SetDur(ConvertTypeToDur(typeStr));
                space->SetDurPpq(duration);
                if (dots > 0) space->SetDots(dots);
                if (!noteID.empty()) {
                    space->SetID(noteID);
                }
                // set @staff attribute, if existing and different from parent staff number
                if (noteStaffNum > 0 && noteStaffNum + staffOffset != staff->GetN())
                    space->SetStaff(
                        space->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(noteStaffNum + staffOffset)));
                this->AddLayerElement(layer, space, duration);
            }
            else {
                MSpace *mSpace = new MSpace();
                if (!noteID.empty()) {
                    mSpace->SetID(noteID);
                }
                this->AddLayerElement(layer, mSpace);
            }
        }
        // we assume /note without /type or with duration of an entire bar to be mRest
        else if (typeStr.empty() || rest.attribute("measure").as_bool()) {
            if (m_slash) {
                MeterSig tmpMeterSig;
                tmpMeterSig.SetCount({ m_meterCount, m_meterSign });
                const int totalCount = tmpMeterSig.GetTotalCount();
                for (int i = totalCount; i > 0; --i) {
                    BeatRpt *slash = new BeatRpt;
                    this->AddLayerElement(layer, slash, duration);
                }
                return;
            }
            else {
                MRest *mRest = new MRest();
                element = mRest;
                if (cue) mRest->SetCue(BOOLEAN_true);
                if (!stepStr.empty()) mRest->SetPloc(ConvertStepToPitchName(stepStr));
                if (!octaveStr.empty()) mRest->SetOloc(std::stoi(octaveStr));
                if (!noteID.empty()) {
                    mRest->SetID(noteID);
                }
                this->AddLayerElement(layer, mRest, duration);
            }
        }
        else {
            if (isTablature) {
                // rest
                TabGrp *tabGrp = new TabGrp();
                element = tabGrp;
                tabGrp->SetDur(ConvertTypeToDur(typeStr));
                tabGrp->SetDurPpq(duration);
                if (dots > 0) tabGrp->SetDots(dots);
                tabGrp->AddChild(new TabDurSym());
                // modern guitar tablature has CMN rests. Lute tablature use rhythm sign over empty tagGrp
                if (staffDef->GetNotationtype() == NOTATIONTYPE_tab_guitar) {
                    tabGrp->AddChild(new Rest());
                }
                this->AddLayerElement(layer, tabGrp, duration);
            }
            else {
                Rest *rest = new Rest();
                element = rest;
                rest->SetColor(node.attribute("color").as_string());
                rest->SetDur(ConvertTypeToDur(typeStr));
                rest->SetDurPpq(duration);
                if (dots > 0) rest->SetDots(dots);
                if (cue) rest->SetCue(BOOLEAN_true);
                if (!stepStr.empty()) rest->SetPloc(ConvertStepToPitchName(stepStr));
                if (!octaveStr.empty()) rest->SetOloc(std::stoi(octaveStr));
                if (!noteID.empty()) {
                    rest->SetID(noteID);
                }
                // set @staff attribute, if existing and different from parent staff number
                if (noteStaffNum > 0 && noteStaffNum + staffOffset != staff->GetN())
                    rest->SetStaff(
                        rest->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(noteStaffNum + staffOffset)));
                this->AddLayerElement(layer, rest, duration);
            }
        }
    }
    else {
        note = new Note();
        element = note;
        // Folio: with markFixes, a note with a pitch is displaced by the octave shifts of its time (see the pitch)
        bool octaveByTime = false;
        note->SetVisible(ConvertWordToBool(node.attribute("print-object").as_string()));
        note->SetColor(node.attribute("color").as_string());
        if (!noteID.empty()) {
            note->SetID(noteID);
        }
        // Folio: relative-x moves the note (head, stem, accidentals) sideways; relative-y would move it off its pitch
        data_MEASUREMENTSIGNED noteHo;
        if (this->ReadTenths(node, "relative-x", noteHo)) note->SetHo(noteHo);
        note->SetScoreTimeOnset(onset); // remember the MIDI onset within that measure
        // set @staff attribute, if existing and different from parent staff number
        if (noteStaffNum > 0 && noteStaffNum + staffOffset != staff->GetN())
            note->SetStaff(
                note->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(noteStaffNum + staffOffset)));

        // accidentals
        for (pugi::xml_node accidental : node.children("accidental")) {
            AddAccidental(accidental, note);
        }
        // Folio: with markFixes, the <accidental-mark>s of a <notations> that holds a mordent (the mordent branch's own
        // select, below) are that mordent's only; upstream adds them to the note too, so each is drawn twice.
        pugi::xml_node mordentNotations;
        if (m_doc->GetOptions()->m_markFixes.GetValue()
            && findNotation("ornaments/*[contains(name(), 'mordent')]")) {
            mordentNotations = notations.node();
        }
        for (pugi::xpath_node accidental : allNotations("notations/accidental-mark")) {
            if (mordentNotations && accidental.node().parent() == mordentNotations) continue;
            AddAccidental(accidental.node(), note);
        }

        // stem direction - taken into account below for the chord or the note
        data_STEMDIRECTION stemDir = STEMDIRECTION_NONE;
        const pugi::xml_node stem = node.child("stem");
        const std::string stemText = stem.text().as_string();
        if (stemText == "down") {
            stemDir = STEMDIRECTION_down;
        }
        else if (stemText == "up") {
            stemDir = STEMDIRECTION_up;
        }

        // pitch and octave, optional, not needed for tablature
        pugi::xml_node pitch = node.child("pitch");
        if (pitch && !isTablature) {
            const std::string stepStr = pitch.child("step").text().as_string();
            const float alterVal = pitch.child("alter").text().as_float();
            const int octaveNum = pitch.child("octave").text().as_int();
            if (!stepStr.empty()) note->SetPname(ConvertStepToPitchName(stepStr));
            // The written octave follows the octave shift of the staff the note is drawn on. The sounding octave
            // is also made explicit when the staff of the layer is shifted, since a cross-staff note is not
            // affected by it.
            // Folio: with markFixes, not by document order: the note is read at its pitch, and kept with its staff
            // and its time (below), for DisplaceOctavesByTime to displace once every part is read.
            octaveByTime = m_doc->GetOptions()->m_markFixes.GetValue();
            if (octaveByTime) {
                note->SetOct(octaveNum);
            }
            else if ((m_octDis[notationStaffN] != 0) || (m_octDis[staff->GetN()] != 0)) {
                note->SetOct(octaveNum - m_octDis[notationStaffN]);
                note->SetOctGes(octaveNum);
            }
            else {
                note->SetOct(octaveNum);
            }

            // adjust accidental (including glyph) based on carried-over accidentals
            // or update the carried-over accidentals with current accidental value.
            if (note->HasPname()) {
                std::string pitchAlter = PitchAlterToString(note->GetPname(), alterVal);
                ListOfObjects accids = note->FindAllDescendantsByType(ACCID);
                if (accids.empty()) {
                    std::vector<musicxml::Accidental> currentAccids;
                    // A natural needs to be explicit when the key signature alters the pitch
                    const auto keyIter = m_keyAlteredPitches.find(notationStaffN);
                    const bool isAlteredByKey
                        = (keyIter != m_keyAlteredPitches.end()) && keyIter->second.contains(note->GetPname());

                    // Use the alter value as key to the accidentals.
                    // In case this alter value is already associated with an accidental, use it here.
                    if (m_alterAccids.contains(pitchAlter)) {
                        currentAccids = m_alterAccids.at(pitchAlter);
                    }
                    // Otherwise, deduce the generic accidental from this alter value.
                    else {
                        currentAccids.push_back(musicxml::Accidental(
                            Att::AccidentalGesturalToWritten(ConvertAlterToAccid(alterVal)), "", ""));
                    }

                    try {
                        for (const auto &current : currentAccids) {
                            // Avoid adding empty accidentals, and naturals that are not altered by the key signature
                            if ((current.m_accid == ACCIDENTAL_WRITTEN_NONE
                                    || (current.m_accid == ACCIDENTAL_WRITTEN_n && !isAlteredByKey))
                                && current.m_glyphName.empty())
                                continue;

                            Accid *accid = new Accid();
                            note->AddChild(accid);
                            accid->SetAccidGes(Att::AccidentalWrittenToGestural(current.m_accid));
                            accid->IsAttribute(true);

                            // Because gestural accidentals do not map 1:1 to written accidentals, we may be losing
                            // information if we rely only on gestural accidentals to look up tuning tones.
                            // Instead, we set the accidental's SMuFL glyph name to whatever was carried over. The
                            // custom tuning will always choose the SMuFL glyph over the written or gestural
                            // accidentals. SPECIAL CASE: When the gestural accidental is the same as the written
                            // accidental we are sure that the gestural accidental will not lose
                            // information, and therefore we don't need to explicitly set the SMuFL glyph. This ensures
                            // that scores that only feature "regular" accidentals will never have redundant SMuFL
                            // glyphs.
                            if (!current.m_glyphName.empty()) {
                                accid->SetGlyphName(current.m_glyphName);
                                accid->SetGlyphAuth(current.m_glyphAuth);
                                accid->IsAttribute(false);
                            }
                            // We have a current.m_accid, avoid adding it if it's the same as the gestural accidental.
                            else if (Att::AccidentalGesturalToWritten(accid->GetAccidGes()) != current.m_accid) {
                                char32_t glyph = Accid::GetAccidGlyph(current.m_accid);
                                accid->SetGlyphName(CustomTuning::GetGlyphName(glyph, m_doc));
                                accid->SetGlyphAuth("smufl");
                                accid->IsAttribute(false);
                            }
                        }
                    }
                    catch (std::out_of_range &e) {
                        LogWarning("MusicXML import: Unexpected pitch %d", note->GetPname());
                    }
                }
                else {
                    m_alterAccids[pitchAlter].clear();
                    for (Object *object : accids) {
                        Accid *accid = vrv_cast<Accid *>(object);
                        data_ACCIDENTAL_GESTURAL ges = Att::AccidentalWrittenToGestural(accid->GetAccid());
                        if (Att::AccidentalGesturalToWritten(ges) != accid->GetAccid()) {
                            accid->SetAccidGes(ges);
                        }
                        m_alterAccids[pitchAlter].push_back(
                            musicxml::Accidental(accid->GetAccid(), accid->GetGlyphName(), accid->GetGlyphAuth()));
                    }
                }
            }
        }
        else if (node.child("unpitched")) {
            pugi::xml_node unpitched = node.child("unpitched");
            const std::string stepStr = unpitched.child("display-step").text().as_string();
            const int octaveNum = unpitched.child("display-octave").text().as_int();
            int loc = note->CalcLoc(ConvertStepToPitchName(stepStr), octaveNum, -2);
            if (m_doc->GetOptions()->m_markFixes.GetValue()) {
                // Folio: MusicXML display positions use the middle line of the
                // five-line percussion staff as their origin on a single line.
                // A crossed hit belongs to the staff on which it is drawn.
                const StaffDef *target = staffDef;
                if (notationStaffN != staff->GetN()) {
                    AttNIntegerComparison byNumber(STAFFDEF, notationStaffN);
                    target = vrv_cast<StaffDef *>(m_doc->GetFirstScoreDef()->FindDescendantByComparison(&byNumber));
                }
                const int lines = target && target->HasLines() ? target->GetLines() : 5;
                if (!unpitched.child("display-step") && !unpitched.child("display-octave")) {
                    loc = lines - 1;
                }
                else if (lines == 1) {
                    loc -= 4;
                }
            }
            note->SetLoc(loc);
            // MIDI key of the note's instrument, or of the only instrument of the part
            const auto &keys = m_unpitchedKeys[node.parent().parent().attribute("id").as_string()];
            const auto key = keys.find(node.child("instrument").attribute("id").as_string());
            if (key != keys.end()) note->SetPnum(key->second);
        }

        // dynamics (MIDI velocity)
        const float dynamics = node.attribute("dynamics").as_float(-1.0);
        if (dynamics >= 0.0) {
            note->SetVel(ConvertDynamicsToMidiVal(dynamics));
        }

        // notehead
        const pugi::xml_node notehead = node.child("notehead");
        if (notehead) {
            note->SetHeadColor(notehead.attribute("color").as_string());
            data_HEADSHAPE shape = ConvertNotehead(notehead.text().as_string());
            if (m_doc->GetOptions()->m_noteheadShapes.GetValue()) {
                const data_DURATION dur = (isChord && stack.back()->Is(CHORD))
                    ? vrv_cast<Chord *>(stack.back())->GetDur()
                    : (typeStr.empty() ? DURATION_4 : ConvertTypeToDur(typeStr));
                if (const char32_t code = MusicXmlHeadGlyph(m_doc->GetResources(), notehead, dur)) {
                    shape.SetHexnum(code);
                }
            }
            else {
                note->SetGlyphName(notehead.attribute("smufl").as_string());
            }
            note->SetHeadShape(shape);
            if (notehead.attribute("parentheses").as_bool()) note->SetHeadMod(NOTEHEADMODIFIER_paren);
            auto noteHeadFill = notehead.attribute("filled");
            if (noteHeadFill) note->SetHeadFill(noteHeadFill.as_bool() ? FILL_solid : FILL_void);
            if (!std::strncmp(notehead.text().as_string(), "none", 4)) note->SetHeadVisible(BOOLEAN_false);
        }
        if (node.child("notehead-text")) LogWarning("MusicXML import: notehead-text is not supported");

        // look at the next note to see if we are starting or ending a chord
        if (node.next_sibling("note").child("chord")) nextIsChord = true;
        Chord *chord = NULL;
        TabGrp *tabGrp = NULL;
        if (isTablature) {
            // create the tabGrp if we are starting a new tabGrp
            if (m_elementStackMap.at(layer).empty() || !m_elementStackMap.at(layer).back()->Is(TABGRP)) {
                tabGrp = new TabGrp();
                tabGrp->SetDur(ConvertTypeToDur(typeStr));
                tabGrp->SetDurPpq(duration);
                if (dots > 0) tabGrp->SetDots(dots);
                if (stemText != "none") tabGrp->AddChild(new TabDurSym());
                this->AddLayerElement(layer, tabGrp, duration);
                m_elementStackMap.at(layer).push_back(tabGrp);
                element = tabGrp;
            }
        }
        else if (nextIsChord) {
            // create the chord if we are starting a new chord
            if (m_elementStackMap.at(layer).empty() || !m_elementStackMap.at(layer).back()->Is(CHORD)) {
                chord = new Chord();
                chord->SetDur(ConvertTypeToDur(typeStr));
                chord->SetDurPpq(duration);
                if (dots > 0) chord->SetDots(dots);
                chord->SetStemDir(stemDir);
                if (!strcmp(notehead.text().as_string(), "cluster")) chord->SetCluster(CLUSTER_white);
                if (stemText == "none") chord->SetStemVisible(BOOLEAN_false);
                if (tremSlashNum > 0) {
                    chord->SetStemMod(chord->AttStems::StrToStemmodifier(std::to_string(tremSlashNum) + "slash"));
                }
                else if (tremSlashNum == 0) {
                    chord->SetStemMod(STEMMODIFIER_z);
                }
                this->AddLayerElement(layer, chord, duration);
                m_elementStackMap.at(layer).push_back(chord);
                element = chord;
                if (cue) chord->SetCue(BOOLEAN_true);
                if (grace) {
                    if (grace.attribute("slash").as_bool()) {
                        chord->SetGrace(GRACE_unacc);
                        chord->SetStemMod(STEMMODIFIER_1slash);
                    }
                    else {
                        chord->SetGrace(GRACE_acc);
                    }
                }
            }
        }
        // If the current note is part of a chord.
        if (!isTablature && (nextIsChord || node.child("chord"))) {
            if (chord == NULL && m_elementStackMap.at(layer).size() > 0
                && m_elementStackMap.at(layer).back()->Is(CHORD)) {
                chord = vrv_cast<Chord *>(m_elementStackMap.at(layer).back());
            }
            if (!chord) {
                LogError("MusicXML import: Chord starting point has not been found");
                delete note;
                return;
            }
            // Mark a chord as cue=true if and only if all its child notes are cue.
            // (This causes it to have a smaller stem).
            if (!cue) {
                chord->SetCue(BOOLEAN_NONE);
            }
            else if (cue && chord->GetCue() != BOOLEAN_NONE) {
                chord->SetCue(BOOLEAN_true);
            }
            grace = pugi::xml_node();
        }

        // Folio: with markFixes, the note is kept for DisplaceOctavesByTime with the staff it is drawn on, its voice
        // and its time (the measure time is not yet past it: a chord's notes all have the first's, and a grace note the
        // running one)
        if (octaveByTime) {
            m_octaveNotes.push_back(musicxml::OctaveNote(
                note, notationStaffN, staffOffset, layer->GetN(), staff->GetN(), this->GetTimePosition(measure)));
        }

        // single grace note
        if (grace) {
            if (grace.attribute("slash").as_bool()) {
                note->SetGrace(GRACE_unacc);
                note->SetStemMod(STEMMODIFIER_1slash);
            }
            else {
                note->SetGrace(GRACE_acc);
            }
        }
        if (cue) note->SetCue(BOOLEAN_true);

        // set attributes to the note if we are not in a chord
        if (!isTablature && (m_elementStackMap.at(layer).empty() || !m_elementStackMap.at(layer).back()->Is(CHORD))) {
            if (!typeStr.empty()) note->SetDur(ConvertTypeToDur(typeStr));
            note->SetDurPpq(duration);
            if (dots > 0) note->SetDots(dots);
            note->SetStemDir(stemDir);
            if (node.attribute("default-y") && stem.attribute("default-y")) {
                float stemLen
                    = abs(node.attribute("default-y").as_float() - stem.attribute("default-y").as_float()) / 5;
                note->SetStemLen(stemLen);
            }
            if (stemText == "none") note->SetStemVisible(BOOLEAN_false);
            if (tremSlashNum > 0) {
                note->SetStemMod(chord->AttStems::StrToStemmodifier(std::to_string(tremSlashNum) + "slash"));
            }
            else if (tremSlashNum == 0) {
                note->SetStemMod(STEMMODIFIER_z);
            }
        }

        // Read a primary beam tip once for the event, including a value on a later chord tone.
        // Ordinary stems, inner stems and grace groups keep their existing rules.
        if (!isTablature && !isChord && !node.child("grace") && node.child("beam")) {
            auto y = stem.attribute("default-y");
            if (chord && !y) {
                for (auto more = node.next_sibling("note"); more && more.child("chord") && !y;
                     more = more.next_sibling("note")) {
                    y = more.child("stem").attribute("default-y");
                }
            }
            if (y) {
                for (const auto beam : node.children("beam")) {
                    if (beam.attribute("number").as_int(1) != 1) continue;
                    if (strcmp(beam.child_value(), "begin") && strcmp(beam.child_value(), "end")) break;
                    std::istringstream stream(y.value());
                    stream.imbue(std::locale::classic());
                    double value = 0.0;
                    std::string rest;
                    if ((stream >> value) && !(stream >> rest) && std::isfinite(value) && (std::abs(value) <= 1000.0)) {
                        auto *holder = chord ? static_cast<StemmedDrawingInterface *>(chord) : note;
                        holder->SetMusicXmlBeamEnd(value);
                    }
                    break;
                }
            }
        }

        // beamspan
        if (!readBeamsAndTuplets) {
            BeamSpan *meiBeamSpan = new BeamSpan();
            meiBeamSpan->SetStartid("#" + element->GetID());
            m_controlElements.push_back({ m_measureCounts.at(measure), meiBeamSpan });
            m_beamspanStack.push_back({ meiBeamSpan, { staff->GetN(), layer->GetN() } });
        }

        // verse / syl
        // In MusicXML, the last note of an extender is marked with <extend type="stop"/>. In MEI, an extender is ended
        // by the presence of a syllable on the next note.
        std::set<int> extenderStops;
        if (!isChord && (element->Is(CHORD) || element->Is(NOTE))) {
            const auto pending = m_pendingExtenderStops.find({ staff->GetN(), layer->GetN() });
            if (pending != m_pendingExtenderStops.end()) {
                extenderStops = pending->second;
                m_pendingExtenderStops.erase(pending);
            }
        }

        for (pugi::xml_node lyric : node.children("lyric")) {
            pugi::xml_node extendStop;
            bool hasStartingExtend = false;
            for (pugi::xml_node extend : lyric.children("extend")) {
                if (HasAttributeWithValue(extend, "type", "stop")) {
                    extendStop = extend;
                }
                else {
                    hasStartingExtend = true;
                }
            }
            if (!lyric.child("text") && !extendStop) continue; // Dorico exports non-valid MusicXML
            short int lyricNumber = lyric.attribute("number").as_int();
            lyricNumber = (lyricNumber < 1) ? 1 : lyricNumber;
            if (extendStop) m_pendingExtenderStops[{ staff->GetN(), layer->GetN() }].insert(lyricNumber);
            if (!lyric.child("text")) continue;
            Verse *verse = new Verse();
            verse->SetColor(lyric.attribute("color").as_string());
            if (lyric.attribute("placement")) {
                verse->SetPlace(verse->AttPlacementRelStaff::StrToStaffrel(lyric.attribute("placement").as_string()));
            }
            verse->SetLabel(lyric.attribute("name").as_string());
            verse->SetN(lyricNumber);
            std::string syllabic = "single";
            for (pugi::xml_node childNode : lyric.children()) {
                if (!strcmp(childNode.name(), "syllabic")) syllabic = GetContent(childNode);
                if (!strcmp(childNode.name(), "text") && !HasAttributeWithValue(lyric, "print-object", "no")) {
                    // const std::string textColor = textNode.attribute("color").as_string();
                    const std::string textStyle = childNode.attribute("font-style").as_string();
                    const std::string textWeight = childNode.attribute("font-weight").as_string();
                    const short int lineThrough = childNode.attribute("line-through").as_int();
                    const std::string lang = childNode.attribute("xml:lang").as_string();
                    std::string textStr = childNode.text().as_string();

                    // convert verse numbers to labels
                    static const std::regex labelSearch("^([^[:alpha:]]*\\d[^[:alpha:]]*)$");
                    std::smatch labelSearchMatches;
                    static const std::regex labelPrefixSearch("^([^[:alpha:]]*\\d[^[:alpha:]]*)[\\s\\u00A0]+");
                    std::smatch labelPrefixSearchMatches;
                    if (!textStr.empty() && std::regex_search(textStr, labelSearchMatches, labelSearch)
                        && labelSearchMatches.ready() && childNode.next_sibling("elision")) {
                        // entire textStr is a label (MusicXML from Finale)

                        Label *label = new Label();

                        Text *text = new Text();
                        text->SetText(UTF8to32(labelSearchMatches[0]));
                        label->AddChild(text);
                        verse->AddChild(label);

                        continue;
                    }
                    else if (!textStr.empty() && std::regex_search(textStr, labelPrefixSearchMatches, labelPrefixSearch)
                        && labelPrefixSearchMatches.ready()) {
                        // first part of textStr is a label (MusicXML from Sibelius, MuseScore)

                        Label *label = new Label();

                        Text *text = new Text();
                        text->SetText(UTF8to32(labelPrefixSearchMatches[0].str().erase(
                            labelPrefixSearchMatches[0].str().find_last_not_of(" \f\n\r\t\v\u00A0") + 1)));
                        label->AddChild(text);
                        verse->AddChild(label);

                        textStr = textStr.erase(0, labelPrefixSearchMatches[0].length());
                    }

                    Syl *syl = new Syl();
                    syl->SetLang(lang.c_str());
                    if (syllabic == "single") {
                        syl->SetWordpos(sylLog_WORDPOS_s);
                        syl->SetCon(sylLog_CON_s);
                    }
                    else if (syllabic == "begin") {
                        syl->SetWordpos(sylLog_WORDPOS_i);
                        syl->SetCon(sylLog_CON_d);
                    }
                    else if (syllabic == "middle") {
                        syl->SetWordpos(sylLog_WORDPOS_m);
                        syl->SetCon(sylLog_CON_d);
                    }
                    else if (syllabic == "end") {
                        syl->SetWordpos(sylLog_WORDPOS_t);
                        syl->SetCon(sylLog_CON_s);
                    }

                    // override @con if we have elisions or extensions
                    if (pugi::xml_node elision = childNode.next_sibling("elision")) {
                        syl->SetCon(ConvertElisionToCon(elision));
                    }
                    else if (hasStartingExtend) {
                        syl->SetCon(sylLog_CON_u);
                    }

                    if (!textStyle.empty()) syl->SetFontstyle(syl->AttTypography::StrToFontstyle(textStyle.c_str()));
                    if (!textWeight.empty())
                        syl->SetFontweight(syl->AttTypography::StrToFontweight(textWeight.c_str()));

                    Text *text = new Text();
                    text->SetText(UTF8to32(textStr));
                    if (lineThrough) {
                        Rend *rend = new Rend();
                        rend->AddChild(text);
                        rend->SetRend(TEXTRENDITION_line_through);
                        syl->AddChild(rend);
                    }
                    else {
                        syl->AddChild(text);
                    }
                    verse->AddChild(syl);
                }
            }
            if (extenderStops.erase(lyricNumber) && !verse->GetFirst(SYL)) {
                verse->AddChild(new Syl());
            }
            // Folio: every syl of the verse takes its <lyric>'s offsets (a verse has none)
            for (Object *child : verse->GetChildren()) {
                if (child->Is(SYL)) this->SetOffsetsFromNode(vrv_cast<Syl *>(child), lyric);
            }
            // TODO Tablature: <tabGrp> does not support child <verse>
            if (element->Is(CHORD) || element->Is(NOTE)) {
                // The verse takes its <lyric>'s id; its syls keep generated ids
                this->SetMarkID(verse, node, lyric);
                element->AddChild(verse);
            }
            else {
                // this should not happen
                delete verse;
            }
        }

        // End extenders by adding a verse with empty syl
        for (int lyricNumber : extenderStops) {
            // TODO Tablature: <tabGrp> does not support child <verse>
            if (element->Is(TABGRP)) continue;
            Verse *verse = new Verse();
            verse->SetN(lyricNumber);
            verse->AddChild(new Syl());
            element->AddChild(verse);
        }

        // slurs
        pugi::xpath_node_set slurs = allNotations("notations/slur");
        for (pugi::xpath_node_set::const_iterator it = slurs.begin(); it != slurs.end(); ++it) {
            pugi::xml_node slur = it->node();
            short int slurNumber = slur.attribute("number").as_int();
            slurNumber = (slurNumber < 1) ? 1 : slurNumber;
            const curvature_CURVEDIR dir = InferCurvedir(slur);
            if (HasAttributeWithValue(slur, "type", "stop")) {
                this->CloseSlur(measure, slurNumber, note, dir, slur);
            }
            else if (HasAttributeWithValue(slur, "type", "start")) {
                Slur *meiSlur = new Slur();
                // color
                meiSlur->SetColor(slur.attribute("color").as_string());
                // lineform
                meiSlur->SetLform(meiSlur->AttLineRendBase::StrToLineform(slur.attribute("line-type").as_string()));
                if (slur.attribute("id")) meiSlur->SetID(slur.attribute("id").as_string());
                this->SetSlurStartOffsets(meiSlur, slur);
                meiSlur->SetStartid("#" + note->GetID());
                // add it to the stack
                m_controlElements.push_back({ m_measureCounts.at(measure), meiSlur });
                this->OpenSlur(measure, slurNumber, meiSlur, dir, slur);
            }
        }

        // articulation
        std::list<Artic *> artics;
        for (pugi::xml_node articulations : notations.node().children("articulations")) {
            // TODO Tablature: <tabGrp> does not support child <artic>
            if (element->Is(TABGRP)) continue;
            for (pugi::xml_node articulation : articulations.children()) {
                Artic *artic = new Artic();
                data_ARTICULATION articVal = ConvertArticulations(articulation.name());
                // Folio: without markFixes, stress and unstress are dropped, as upstream drops them
                if (!m_doc->GetOptions()->m_markFixes.GetValue()
                    && (articVal == ARTICULATION_stress || articVal == ARTICULATION_unstress)) {
                    articVal = ARTICULATION_NONE;
                }
                const bool detachedLegato = !std::strcmp(articulation.name(), "detached-legato");
                if (detachedLegato) {
                    // we need to split up this one
                    artic->SetArtic({ articVal });
                    artic->SetColor(articulation.attribute("color").as_string());
                    artic->SetPlace(
                        artic->AttPlacementRelEvent::StrToStaffrel(articulation.attribute("placement").as_string()));
                    this->SetMarkID(artic, node, articulation);
                    this->SetOffsetsFromNode(artic, articulation);
                    artics.push_back(artic);
                    artic = new Artic();
                    articVal = ARTICULATION_ten;
                }
                if (articVal == ARTICULATION_NONE) {
                    delete artic;
                    continue;
                }
                artic->SetArtic({ articVal });
                artic->SetColor(articulation.attribute("color").as_string());
                artic->SetPlace(
                    artic->AttPlacementRelEvent::StrToStaffrel(articulation.attribute("placement").as_string()));
                // The tenuto half of a detached-legato takes the staccato half's id plus ".tenuto", and its offsets
                this->SetMarkID(artic, node, articulation, detachedLegato ? ".tenuto" : "");
                this->SetOffsetsFromNode(artic, articulation);
                // Always put stacc at the front of the list
                (artic->GetArticFirst() == ARTICULATION_stacc) ? artics.push_front(artic) : artics.push_back(artic);
            }
        }
        for (Artic *artic : artics) element->AddChild(artic);
        // Not strictly necessary
        artics.clear();

        // technical
        for (pugi::xml_node technical : notations.node().children("technical")) {
            for (pugi::xml_node technicalChild : technical.children()) {
                const std::string technicalChildName = technicalChild.name();

                // fingering
                if (technicalChildName == "fingering") {
                    const std::string fingText = technicalChild.text().as_string();
                    Fing *fing = new Fing();
                    this->SetMarkID(fing, node, technicalChild);
                    this->SetOffsetsFromNode(fing, technicalChild);
                    Text *text = new Text();
                    text->SetText(UTF8to32(fingText));
                    m_controlElements.push_back({ m_measureCounts.at(measure), fing });
                    const std::string startID = note ? ("#" + note->GetID()) : m_ID;
                    fing->SetStartid(startID);
                    fing->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
                    fing->SetPlace(
                        fing->AttPlacementRelStaff::StrToStaffrel(technicalChild.attribute("placement").as_string()));
                    fing->AddChild(text);
                }
                else if (technicalChildName == "thumb-position") {
                    continue;
                }
                else if (technicalChildName == "string") {
                    // Upstream drops a string number on a staff that is not tablature. With markFixes it draws there
                    // as a fingering does, its number circled. One with no number (invalid MusicXML) is still dropped:
                    // an empty circled rend has no content box, so its circle would be drawn far off the page. So is
                    // one beside a <fret> in its <technical>: the pair is tablature data, not a printed string number.
                    const std::string stringText = technicalChild.text().as_string();
                    const bool hasNumber = (stringText.find_first_not_of(" \t\n\r") != std::string::npos);
                    if (isTablature || !m_doc->GetOptions()->m_markFixes.GetValue() || !hasNumber
                        || technical.child("fret")) {
                        continue; // as upstream; on a tablature staff, handled with fret
                    }
                    Fing *fing = new Fing();
                    this->SetMarkID(fing, node, technicalChild);
                    this->SetOffsetsFromNode(fing, technicalChild);
                    Rend *rend = new Rend();
                    rend->SetRend(TEXTRENDITION_circle);
                    Text *text = new Text();
                    text->SetText(UTF8to32(stringText));
                    rend->AddChild(text);
                    m_controlElements.push_back({ m_measureCounts.at(measure), fing });
                    const std::string startID = note ? ("#" + note->GetID()) : m_ID;
                    fing->SetStartid(startID);
                    fing->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
                    fing->SetPlace(
                        fing->AttPlacementRelStaff::StrToStaffrel(technicalChild.attribute("placement").as_string()));
                    fing->AddChild(rend);
                }
                else if (technicalChildName == "fret") {
                    assert(isTablature);

                    // set @tab.string and @tab.fret
                    const int fret = technicalChild.text().as_int();
                    const int course = technical.child("string").text().as_int();
                    note->SetTabFret(fret);
                    note->SetTabCourse(course);

                    // Do we have the pitch for this note, if so do we have the tuning for this course?
                    pugi::xml_node pitch = node.child("pitch");
                    Tuning *tuning = staffDef ? vrv_cast<Tuning *>(staffDef->FindDescendantByType(TUNING)) : NULL;
                    if (tuning && pitch) {
                        AttNNumberLikeComparison cnc(COURSE, std::to_string(course));
                        Course *courseTuning = vrv_cast<Course *>(tuning->FindDescendantByComparison(&cnc));

                        if (!courseTuning) {
                            // we have the note's pitch, but not the course's tuning, set it

                            const int midi = PitchToMidi(pitch.child("step").text().as_string(),
                                pitch.child("alter").text().as_int(),
                                pitch.child("octave").text().as_int()); // note's midi note number

                            // course's pitch
                            std::string stepStr;
                            int alterNum = 0;
                            int octaveNum = 0;
                            this->MidiToPitch(midi - fret, stepStr, alterNum, octaveNum);

                            courseTuning = new Course();
                            tuning->AddChild(courseTuning);

                            courseTuning->SetN(std::to_string(course));
                            courseTuning->SetPname(ConvertStepToPitchName(stepStr));
                            courseTuning->SetOct(octaveNum);

                            if (alterNum != 0) {
                                static_assert(
                                    static_cast<int>(ACCIDENTAL_WRITTEN_f) == static_cast<int>(ACCIDENTAL_GESTURAL_f));
                                static_assert(
                                    static_cast<int>(ACCIDENTAL_WRITTEN_s) == static_cast<int>(ACCIDENTAL_GESTURAL_s));
                                courseTuning->SetAccid(
                                    static_cast<data_ACCIDENTAL_WRITTEN>(ConvertAlterToAccid(alterNum)));
                            }
                        }
                    }
                }
                else {
                    pugi::xml_node articulation = technicalChild;
                    Artic *artic = new Artic();
                    data_ARTICULATION articVal = ConvertArticulations(articulation.name());
                    // Folio: a <stress> or <unstress> misplaced in <technical> stays as upstream reads it without
                    // markFixes (an artic with no value)
                    if (!m_doc->GetOptions()->m_markFixes.GetValue()
                        && (articVal == ARTICULATION_stress || articVal == ARTICULATION_unstress)) {
                        articVal = ARTICULATION_NONE;
                    }
                    if (articVal != ARTICULATION_NONE) artic->SetArtic({ articVal });
                    artic->SetColor(articulation.attribute("color").as_string());
                    artic->SetGlyphName(articulation.attribute("smufl").as_string());
                    artic->SetPlace(
                        artic->AttPlacementRelEvent::StrToStaffrel(articulation.attribute("placement").as_string()));
                    artic->SetType("technical");
                    this->SetMarkID(artic, node, articulation);
                    this->SetOffsetsFromNode(artic, articulation);
                    element->AddChild(artic);
                }
            }
        }

        // Read ties after technical notation has set the TAB course and fret.
        this->ReadMusicXmlTies(node, layer, note, measure);

        // add the note to the layer or to the current container
        this->AddLayerElement(layer, note, duration);

        // if we are ending a chord or tabGrp remove it from the stack
        if (!nextIsChord) {
            const ClassId classId = isTablature ? TABGRP : CHORD;
            if (!m_elementStackMap.at(layer).empty() && m_elementStackMap.at(layer).back()->Is(classId)) {
                this->SetChordStaff(layer);
                // Folio: the chord is complete, so its stem length can be read from all its notes
                if (classId == CHORD) this->SetChordStemLen(layer, node);

                this->RemoveLastFromStack(classId, layer);
            }
        }
    }

    m_ID = "#" + element->GetID();

    // breath marks
    pugi::xpath_node xmlBreath = findNotation("articulations/breath-mark");
    if (xmlBreath) {
        Breath *breath = new Breath();
        this->SetMarkID(breath, node, xmlBreath.node());
        this->SetOffsetsFromNode(breath, xmlBreath.node());
        m_controlElements.push_back({ m_measureCounts.at(measure), breath });
        breath->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        breath->SetPlace(
            breath->AttPlacementRelStaff::StrToStaffrel(xmlBreath.node().attribute("placement").as_string()));
        breath->SetColor(xmlBreath.node().attribute("color").as_string());
        breath->SetTstamp((double)(m_durTotal + duration) * (double)m_meterUnit / (double)(4 * m_ppq) + 0.9);
        // With markFixes, the value gives the breath its glyph (upstream draws every breath mark as a comma); an empty
        // value gives none. smufl.h has no names for E4CF and E4D0: the fork adds their data by hand, outside
        // fonts/supported.xml, and a font without them draws the comma (Breath::GetBreathGlyph).
        if (m_doc->GetOptions()->m_markFixes.GetValue()) {
            static const std::map<std::string, char32_t> BreathMark2Glyph{
                { "comma", SMUFL_E4CE_breathMarkComma }, //
                { "tick", 0xE4CF }, // breathMarkTick
                { "upbow", 0xE4D0 }, // breathMarkUpbow
                { "salzedo", SMUFL_E4D5_breathMarkSalzedo } //
            };
            const auto glyph = BreathMark2Glyph.find(xmlBreath.node().text().as_string());
            if (glyph != BreathMark2Glyph.end()) {
                breath->SetGlyphAuth("smufl");
                breath->SetGlyphNum(glyph->second);
            }
        }
    }

    // caesura
    pugi::xpath_node xmlCaesura = findNotation("articulations/caesura");
    if (xmlCaesura) {
        Caesura *caesura = new Caesura();
        this->SetMarkID(caesura, node, xmlCaesura.node());
        this->SetOffsetsFromNode(caesura, xmlCaesura.node());
        m_controlElements.push_back({ m_measureCounts.at(measure), caesura });
        caesura->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        caesura->SetPlace(
            caesura->AttPlacementRelStaff::StrToStaffrel(xmlCaesura.node().attribute("placement").as_string()));
        caesura->SetColor(xmlCaesura.node().attribute("color").as_string());
        caesura->SetTstamp((double)(m_durTotal + duration) * (double)m_meterUnit / (double)(4 * m_ppq) + 0.9);
        // With markFixes, the value gives the caesura its glyph (upstream draws every caesura as the plain one); an
        // empty value gives none.
        if (m_doc->GetOptions()->m_markFixes.GetValue()) {
            static const std::map<std::string, char32_t> Caesura2Glyph{
                { "normal", SMUFL_E4D1_caesura }, //
                { "thick", SMUFL_E4D2_caesuraThick }, //
                { "short", SMUFL_E4D3_caesuraShort }, //
                { "curved", SMUFL_E4D4_caesuraCurved }, //
                { "single", SMUFL_E4D7_caesuraSingleStroke } //
            };
            const auto glyph = Caesura2Glyph.find(xmlCaesura.node().text().as_string());
            if (glyph != Caesura2Glyph.end()) {
                caesura->SetGlyphAuth("smufl");
                caesura->SetGlyphNum(glyph->second);
            }
        }
    }

    // add duration to measure time
    if (!nextIsChord) m_durTotal += duration;

    // dynamics
    pugi::xml_node xmlDynam = notations.node().child("dynamics");
    if (xmlDynam) {
        Dynam *dynam = new Dynam();
        m_controlElements.push_back({ m_measureCounts.at(measure), dynam });
        dynam->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        dynam->SetStartid(m_ID);
        this->SetIDFromNode(dynam, xmlDynam);
        this->SetOffsetsFromNode(dynam, xmlDynam);
        // place
        dynam->SetPlace(dynam->AttPlacementRelStaff::StrToStaffrel(xmlDynam.attribute("placement").as_string()));
        int defaultY = xmlDynam.attribute("default-y").as_int();
        defaultY = defaultY * 10; // Folio: relative-y is an offset (vo), not part of the vgrp key
        defaultY = (defaultY < 0) ? std::abs(defaultY) : defaultY + 2000;
        dynam->SetVgrp(defaultY);
        std::string dynamStr;
        for (pugi::xml_node xmlDynamPart : xmlDynam.children()) {
            if (std::string(xmlDynamPart.name()) == "other-dynamics") {
                dynamStr += xmlDynamPart.text().as_string();
            }
            else {
                dynamStr += xmlDynamPart.name();
            }
            if (xmlDynamPart != xmlDynam.last_child()) dynamStr += " ";
        }
        Text *text = new Text();
        text->SetText(UTF8to32(dynamStr));
        dynam->AddChild(text);
    }

    // fermatas
    // Folio: with markFixes, every <fermata> of the <notations> read makes a fermata; without it, the first only, as
    // upstream reads it
    for (pugi::xml_node xmlFermata = notations.node().child("fermata"); xmlFermata;
         xmlFermata = xmlFermata.next_sibling("fermata")) {
        Fermata *fermata = new Fermata();
        m_controlElements.push_back({ m_measureCounts.at(measure), fermata });
        fermata->SetStartid(m_ID);
        fermata->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        if (xmlFermata.attribute("id")) fermata->SetID(xmlFermata.attribute("id").as_string());
        this->ShapeFermata(fermata, xmlFermata);
        if (!m_doc->GetOptions()->m_markFixes.GetValue()) break;
    }

    // glissando and slide
    pugi::xpath_node_set glissandi = notations ? notations.node().select_nodes("glissando|slide") : pugi::xpath_node_set();
    for (pugi::xpath_node_set::const_iterator it = glissandi.begin(); it != glissandi.end(); ++it) {
        std::string noteID = m_ID;
        // prevent from using chords or tabGrps
        if (element->Is(CHORD) || element->Is(TABGRP)) noteID = "#" + element->GetChild(0)->GetID();
        pugi::xml_node xmlGlissando = it->node();
        if (HasAttributeWithValue(xmlGlissando, "type", "start")) {
            Gliss *gliss = new Gliss();
            m_controlElements.push_back({ m_measureCounts.at(measure), gliss });
            gliss->SetColor(xmlGlissando.attribute("color").as_string());
            gliss->SetLform(gliss->AttLineRendBase::StrToLineform(xmlGlissando.attribute("line-type").as_string()));
            gliss->SetN(xmlGlissando.attribute("number").as_string());
            gliss->SetStartid(noteID);
            gliss->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
            gliss->SetType(xmlGlissando.name());
            if (xmlGlissando.attribute("id")) gliss->SetID(xmlGlissando.attribute("id").as_string());
            // Folio: the start's relative-x and relative-y move the start end alone (startho, startvo), as a slur's
            this->SetSpanStartOffsets(gliss, xmlGlissando);
            m_glissStack.push_back(gliss);
        }
        else if (!m_glissStack.empty()) {
            short int extNumber = xmlGlissando.attribute("number").as_int();
            std::vector<Gliss *>::iterator iter = m_glissStack.begin();
            while (iter != m_glissStack.end()) {
                if ((atoi(((*iter)->GetN()).c_str()) == extNumber) && ((*iter)->GetType() == xmlGlissando.name())) {
                    (*iter)->SetEndid(noteID);
                    // Folio: the stop's relative-x and relative-y move the stop end alone (endho, endvo)
                    this->SetSpanEndOffsets(*iter, xmlGlissando);
                    iter = m_glissStack.erase(iter);
                }
                else {
                    ++iter;
                }
            }
        }
    }

    // mordents
    pugi::xpath_node xmlMordent = findNotation("ornaments/*[contains(name(), 'mordent')]");
    if (xmlMordent) {
        Mordent *mordent = new Mordent();
        this->SetMarkID(mordent, node, xmlMordent.node());
        this->SetOffsetsFromNode(mordent, xmlMordent.node());
        m_controlElements.push_back({ m_measureCounts.at(measure), mordent });
        mordent->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        mordent->SetStartid(m_ID);
        // color
        mordent->SetColor(xmlMordent.node().attribute("color").as_string());
        // long
        mordent->SetLong(ConvertWordToBool(xmlMordent.node().attribute("long").as_string()));
        // place
        mordent->SetPlace(
            mordent->AttPlacementRelStaff::StrToStaffrel(xmlMordent.node().attribute("placement").as_string()));
        // form
        mordent->SetForm(mordentLog_FORM_lower);
        if (!std::strncmp(xmlMordent.node().name(), "inverted", 7)) {
            mordent->SetForm(mordentLog_FORM_upper);
        }
        // The mordent's accidental marks: those in <notations> itself, then, with markFixes, the ones directly after
        // the mordent in <ornaments>, up to the next element that is not one (upstream ignores these). Read last, one
        // of these overrides one in <notations> that names the same place.
        std::vector<pugi::xml_node> xmlAccidMarks;
        for (pugi::xml_node xmlAccidMark : notations.node().children("accidental-mark")) {
            xmlAccidMarks.push_back(xmlAccidMark);
        }
        if (m_doc->GetOptions()->m_markFixes.GetValue()) {
            for (pugi::xml_node sibling = xmlMordent.node().next_sibling(); sibling; sibling = sibling.next_sibling()) {
                if (sibling.type() != pugi::node_element) continue;
                if (std::strcmp(sibling.name(), "accidental-mark")) break;
                xmlAccidMarks.push_back(sibling);
            }
        }
        for (pugi::xml_node xmlAccidMark : xmlAccidMarks) {
            const data_ACCIDENTAL_WRITTEN accid = ConvertAccidentalToAccid(xmlAccidMark.text().as_string());
            if (HasAttributeWithValue(xmlAccidMark, "placement", "above")) {
                mordent->SetAccidupper(accid);
            }
            else if (HasAttributeWithValue(xmlAccidMark, "placement", "below")) {
                mordent->SetAccidlower(accid);
            }
            else {
                if (mordent->GetForm() == mordentLog_FORM_upper) mordent->SetAccidupper(accid);
                if (mordent->GetForm() == mordentLog_FORM_lower) mordent->SetAccidlower(accid);
            }
        }
        if (BOOLEAN_true == mordent->GetLong()) {
            int mordentFlags = (mordentLog_FORM_upper == mordent->GetForm()) ? FORM_Inverted : FORM_Normal;
            if (xmlMordent.node().attribute("approach")) {
                mordentFlags |= (std::string(xmlMordent.node().attribute("approach").as_string()) == "above")
                    ? APPR_Above
                    : APPR_Below;
            }
            if (xmlMordent.node().attribute("departure")) {
                mordentFlags |= (std::string(xmlMordent.node().attribute("departure").as_string()) == "above")
                    ? DEP_Above
                    : DEP_Below;
            }
            const std::string smuflCode = GetOrnamentGlyphNumber(mordentFlags);
            if (!smuflCode.empty()) {
                AttModule::SetExternalsymbols(mordent, "glyph.num", smuflCode);
                AttModule::SetExternalsymbols(mordent, "glyph.auth", "smufl");
            }
        }
    }

    // schleifer/haydn (counts as mordent with different glyph)
    pugi::xpath_node xmlExtOrnament
        = findNotation("ornaments/*[contains(name(), 'schleifer') or contains(name(), 'haydn')]");
    if (xmlExtOrnament) {
        Mordent *mordent = new Mordent();
        this->SetMarkID(mordent, node, xmlExtOrnament.node());
        this->SetOffsetsFromNode(mordent, xmlExtOrnament.node());
        m_controlElements.push_back({ m_measureCounts.at(measure), mordent });
        mordent->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        mordent->SetStartid(m_ID);
        // color
        mordent->SetColor(xmlExtOrnament.node().attribute("color").as_string());
        // place
        mordent->SetPlace(
            mordent->AttPlacementRelStaff::StrToStaffrel(xmlExtOrnament.node().attribute("placement").as_string()));
        const bool isHaydn = std::string(xmlExtOrnament.node().name()) == "haydn";
        AttModule::SetExternalsymbols(mordent, "glyph.num", isHaydn ? "U+E56F" : "U+E587");
        AttModule::SetExternalsymbols(mordent, "glyph.auth", "smufl");
    }

    // trill
    pugi::xpath_node xmlTrill = findNotation("ornaments/trill-mark");
    pugi::xpath_node xmlTrillLine = findNotation("ornaments/wavy-line[@type='start']");
    if (xmlTrill || xmlTrillLine) {
        Trill *trill = new Trill();
        // The trill mark gives the id; a wavy line with no trill mark gives its own
        this->SetMarkID(trill, node, xmlTrill ? xmlTrill.node() : xmlTrillLine.node());
        // Folio: the trill mark gives its offsets (ho and vo), with or without a line: the line starts at the moved
        // mark (View::DrawTrillExtension). A start wavy line gives its relative-x to the line's start (startho); its
        // relative-y, as a line start's, only with no trill mark, since with one the mark's places both
        if (xmlTrill) this->SetOffsetsFromNode(trill, xmlTrill.node());
        if (xmlTrillLine) {
            if (xmlTrill) {
                data_MEASUREMENTSIGNED value;
                if (this->ReadTenths(xmlTrillLine.node(), "relative-x", value)) trill->SetStartho(value);
            }
            else {
                this->SetLineStartOffsets(trill, xmlTrillLine.node());
            }
        }
        m_controlElements.push_back({ m_measureCounts.at(measure), trill });
        trill->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        trill->SetStartid(m_ID);
        // color
        trill->SetColor(xmlTrill.node().attribute("color").as_string());
        // place
        trill->SetPlace(trill->AttPlacementRelStaff::StrToStaffrel(xmlTrill.node().attribute("placement").as_string()));
        if (xmlTrillLine) {
            trill->SetExtender(BOOLEAN_true);
            trill->SetN(xmlTrillLine.node().attribute("number").as_string());
            if (!xmlTrill) {
                trill->SetLstartsym(LINESTARTENDSYMBOL_none);
                trill->SetColor(xmlTrillLine.node().attribute("color").as_string());
                trill->SetPlace(
                    trill->AttPlacementRelStaff::StrToStaffrel(xmlTrillLine.node().attribute("placement").as_string()));
            }
            musicxml::OpenSpanner openTrill(1, m_measureCounts.at(measure));
            m_trillStack.push_back({ trill, openTrill });
        }
        for (pugi::xml_node xmlAccidMark = xmlTrill.node().next_sibling("accidental-mark"); xmlAccidMark;
            xmlAccidMark = xmlAccidMark.next_sibling("accidental-mark")) {
            if (HasAttributeWithValue(xmlAccidMark, "placement", "below")) {
                trill->SetAccidlower(ConvertAccidentalToAccid(xmlAccidMark.text().as_string()));
            }
            else {
                trill->SetAccidupper(ConvertAccidentalToAccid(xmlAccidMark.text().as_string()));
            }
        }
    }
    if (!m_trillStack.empty() && findNotation("ornaments/wavy-line[@type='stop']")) {
        short int extNumber
            = findNotation("ornaments/wavy-line[@type='stop']").node().attribute("number").as_int();
        // Folio: the stop, whose relative-x moves the end of each line it closes (endho)
        const pugi::xml_node xmlTrillStop = findNotation("ornaments/wavy-line[@type='stop']").node();
        std::vector<std::pair<Trill *, musicxml::OpenSpanner>>::iterator iter = m_trillStack.begin();
        while (iter != m_trillStack.end()) {
            const int measureDifference = GetTstampMeasureOffset(iter->second.m_lastMeasureCount, m_measureCounts.at(measure));
            if (atoi(((iter->first)->GetN()).c_str()) == extNumber) {
                (iter->first)
                    ->SetTstamp2(std::pair<int, double>(
                        measureDifference, (double)(m_durTotal) * (double)m_meterUnit / (double)(4 * m_ppq) + 1));
                this->SetLineEndOffsets(iter->first, xmlTrillStop);
                iter = m_trillStack.erase(iter);
            }
            else {
                ++iter;
            }
        }
    }

    // turns
    pugi::xpath_node xmlTurn = findNotation("ornaments/*[contains(name(), 'turn')]");
    if (xmlTurn) {
        Turn *turn = new Turn();
        this->SetMarkID(turn, node, xmlTurn.node());
        this->SetOffsetsFromNode(turn, xmlTurn.node());
        m_controlElements.push_back({ m_measureCounts.at(measure), turn });
        turn->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        turn->SetStartid(m_ID);
        turn->SetColor(xmlTurn.node().attribute("color").as_string());
        turn->SetPlace(turn->AttPlacementRelStaff::StrToStaffrel(xmlTurn.node().attribute("placement").as_string()));
        turn->SetForm(turnLog_FORM_upper);
        for (pugi::xml_node xmlAccidMark = xmlTurn.node().next_sibling("accidental-mark"); xmlAccidMark;
            xmlAccidMark = xmlAccidMark.next_sibling("accidental-mark")) {
            if (HasAttributeWithValue(xmlAccidMark, "placement", "above")) {
                turn->SetAccidupper(ConvertAccidentalToAccid(xmlAccidMark.text().as_string()));
            }
            else if (HasAttributeWithValue(xmlAccidMark, "placement", "below")) {
                turn->SetAccidlower(ConvertAccidentalToAccid(xmlAccidMark.text().as_string()));
            }
            else {
                LogWarning("MusicXML import: Cannot add an accidental to a turn without placement");
            }
        }
        if (xmlTurn.node().attribute("slash").as_bool()) {
            AttModule::SetExternalsymbols(turn, "glyph.auth", "smufl");
            AttModule::SetExternalsymbols(turn, "glyph.num", "U+E569");
        }
        if (!std::strncmp(xmlTurn.node().name(), "inverted", 8)) {
            turn->SetForm(turnLog_FORM_lower);
            if (std::string(xmlTurn.node().name()).find("vertical") != std::string::npos) {
                turn->SetType("vertical");
                AttModule::SetExternalsymbols(turn, "glyph.auth", "smufl");
                AttModule::SetExternalsymbols(turn, "glyph.num", "U+E56B");
            }
        }
        if (!std::strncmp(xmlTurn.node().name(), "delayed", 7)) {
            turn->SetDelayed(BOOLEAN_true);
            // Folio: with markFixes, a delayed inverted turn is inverted too (upstream draws it as a delayed turn)
            if (m_doc->GetOptions()->m_markFixes.GetValue()
                && !std::strcmp(xmlTurn.node().name(), "delayed-inverted-turn")) {
                turn->SetForm(turnLog_FORM_lower);
            }
        }
        if (!std::strncmp(xmlTurn.node().name(), "vertical", 8)) {
            turn->SetType("vertical");
            AttModule::SetExternalsymbols(turn, "glyph.auth", "smufl");
            AttModule::SetExternalsymbols(turn, "glyph.num", "U+E56A");
        }
    }

    // arpeggio
    pugi::xpath_node xmlArpeggiate = findNotation("*[contains(name(), 'arpeggiate')]");
    if (xmlArpeggiate) {
        std::string elementID = (isTablature) ? note->GetID() : element->GetID();
        short int arpegN = xmlArpeggiate.node().attribute("number").as_int();
        arpegN = (arpegN < 1) ? 1 : arpegN;
        const std::string direction = xmlArpeggiate.node().attribute("direction").as_string();
        bool added = false;
        if (!m_ArpeggioStack.empty()) { // check existing arpeggios
            for (const auto &iter : m_ArpeggioStack) {
                if (iter.second.m_arpegN == arpegN && onset == iter.second.m_timeStamp) {
                    // don't add other chord notes, because the chord is already referenced.
                    if (isTablature || !isChord) iter.first->GetPlistInterface()->AddRef("#" + elementID);
                    added = true; // so that no new Arpeg gets created below
                    break;
                }
            }
        }
        if (!added) {
            Arpeg *arpeggio = new Arpeg();
            // The <arpeggiate> or <non-arpeggiate> that makes the arpeggio gives the id; those joining it give none
            this->SetMarkID(arpeggio, node, xmlArpeggiate.node());
            // Folio: with markFixes, an <arpeggiate> gives its offsets too (upstream reads none). A <non-arpeggiate>
            // gives none, with or without it: Folio's reader writes relative-x="20" on a right bracket, which would
            // move it onto its chord's note heads, not past them
            if (m_doc->GetOptions()->m_markFixes.GetValue() && std::strncmp(xmlArpeggiate.node().name(), "non", 3)) {
                this->SetOffsetsFromNode(arpeggio, xmlArpeggiate.node());
            }
            arpeggio->GetPlistInterface()->AddRef("#" + elementID);
            // color
            arpeggio->SetColor(xmlArpeggiate.node().attribute("color").as_string());
            // direction (up/down) and in MEI arrow
            if (!direction.empty()) {
                arpeggio->SetArrow(BOOLEAN_true);
                if (direction == "up") {
                    arpeggio->SetOrder(arpegLog_ORDER_up);
                }
                else if (direction == "down") {
                    arpeggio->SetOrder(arpegLog_ORDER_down);
                }
                else {
                    arpeggio->SetOrder(arpegLog_ORDER_NONE);
                }
            }
            if (!std::strncmp(xmlArpeggiate.node().name(), "non", 3)) {
                arpeggio->SetOrder(arpegLog_ORDER_nonarp);
            }
            m_ArpeggioStack.push_back({ arpeggio, musicxml::OpenArpeggio(arpegN, onset) });
            m_controlElements.push_back({ m_measureCounts.at(measure), arpeggio });
        }
    }

    // tremolo end
    if (tremolo) {
        if (HasAttributeWithValue(tremolo.node(), "type", "stop")) {
            this->RemoveLastFromStack(FTREM, layer);
        }
        else if (!HasAttributeWithValue(tremolo.node(), "type", "start") && !isChord) {
            this->RemoveLastFromStack(BTREM, layer);
        }
    }

    // A single note can finish both the inner and the surrounding tuplet.
    const auto tupletStops = allNotations("notations/tuplet[@type='stop']");
    for (size_t i = 0; i < tupletStops.size(); ++i) {
        this->RemoveLastFromStack(TUPLET, layer);
    }

    // beam end
    bool beamEnd = node.child("beam") && node.select_node("beam[text()='end']");
    if (beamEnd) {
        int breakSec = (int)node.select_nodes("beam[text()='continue']").size();
        if (breakSec) {
            if (element->Is(NOTE)) {
                Note *note = vrv_cast<Note *>(element);
                note->SetBreaksec(breakSec);
            }
            else if (element->Is(CHORD)) {
                Chord *chord = vrv_cast<Chord *>(element);
                chord->SetBreaksec(breakSec);
            }
            else if (element->Is(TABGRP)) {
                TabGrp *tabGrp = vrv_cast<TabGrp *>(element);
                tabGrp->SetBreaksec(breakSec);
            }
            if (element->Is(REST)) {
                Rest *rest = vrv_cast<Rest *>(element);
                rest->SetBreaksec(breakSec);
            }
        }
        else {
            if (IsInStack(BEAM, layer)) {
                this->RemoveLastFromStack(BEAM, layer);
            }
            else {
                this->CloseBeamSpan(staff, layer, element);
            }
        }
    }

    if (endAfterGroup) this->RemoveLastFromStack(GRACEGRP, layer);

    // add StartIDs to dir, dynam, and pedal
    if (!m_dirStack.empty()) {
        for (Dir *dir : m_dirStack) {
            if (!dir->HasStaff()) {
                dir->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
            }
        }
        m_dirStack.clear();
    }
    if (!m_dynamStack.empty()) {
        for (Dynam *dynam : m_dynamStack) {
            if (!dynam->HasStaff()) {
                dynam->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
            }
        }
        m_dynamStack.clear();
    }
    if (!m_harmStack.empty()) {
        for (Harm *harm : m_harmStack) {
            harm->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
        }
        m_harmStack.clear();
    }
    if (!m_octaveStack.empty()) {
        for (Octave *oct : m_octaveStack) {
            oct->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
            oct->SetStartid(m_ID);
        }
        m_octaveStack.clear();
    }
    if (!m_pedalStack.empty()) {
        for (Pedal *ped : m_pedalStack) {
            if (!ped->HasStaff()) {
                ped->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
            }
        }
        m_pedalStack.clear();
    }
    if (!m_bracketStack.empty()) {
        for (const auto &iter : m_bracketStack) {
            if (!(iter.first)->HasStaff())
                iter.first->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
        }
    }
    if (!m_tempoStack.empty()) {
        for (Tempo *tempo : m_tempoStack) {
            if (!tempo->HasStaff())
                tempo->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
        }
        m_tempoStack.clear();
    }
}

void MusicXmlInput::AddAccidental(pugi::xml_node accidental, Note *note)
{
    assert(accidental);
    assert(note);

    Accid *accid = new Accid();
    accid->SetAccid(ConvertAccidentalToAccid(accidental.text().as_string()));
    accid->SetColor(accidental.attribute("color").as_string());
    accid->SetGlyphName(accidental.attribute("smufl").as_string());
    if (accid->HasGlyphName()) {
        accid->SetGlyphAuth("smufl");
        if (!accid->HasAccid()) {
            accid->SetAccid(ACCIDENTAL_WRITTEN_n);
        }
    }
    accid->SetPlace(accid->AttPlacementRelEvent::StrToStaffrel(accidental.attribute("placement").as_string()));
    if (accidental.attribute("id")) accid->SetID(accidental.attribute("id").as_string());
    if (HasAttributeWithValue(accidental, "cautionary", "yes")) accid->SetFunc(accidLog_FUNC_caution);
    if (HasAttributeWithValue(accidental, "editorial", "yes")) accid->SetFunc(accidLog_FUNC_edit);
    if (HasAttributeWithValue(accidental, "bracket", "yes")) accid->SetEnclose(ENCLOSURE_brack);
    if (HasAttributeWithValue(accidental, "parentheses", "yes")) accid->SetEnclose(ENCLOSURE_paren);
    if (!strcmp(accidental.name(), "accidental-mark")) accid->SetOnstaff(BOOLEAN_false);
    note->AddChild(accid);
}

void MusicXmlInput::ReadPartDisplay(pugi::xml_node node, Measure *measure, int staffN, bool group)
{
    const pugi::xml_node name = node.child("part-name-display");
    const pugi::xml_node abbr = node.child("part-abbreviation-display");
    if (!name && !abbr) return;
    const auto read = [this](pugi::xml_node display) {
        return this->HasAttributeWithValue(display, "print-object", "no") ? std::u32string()
                                                                         : UTF8to32(StyleLabel(display));
    };
    Measure::PartDisplay change{ staffN, group, std::nullopt, std::nullopt };
    if (name) change.name = read(name);
    if (abbr) change.abbreviation = read(abbr);
    measure->AddPartDisplay(change);
}

void MusicXmlInput::ReadMusicXmlPrint(pugi::xml_node node, Section *section, Measure *measure)
{
    assert(node);
    assert(section);
    assert(measure);

    // Folio: new-system="no" keeps the measure on the same system as the measure before it (in smart breaks). A page
    // break on the same print wins.
    if (this->HasAttributeWithValue(node, "new-system", "no") && !node.attribute("new-page").as_bool()) {
        measure->SetKeptWithPrevious(true);
    }

    if (node.attribute("new-page").as_bool()) {
        const int pageBreaks = node.attribute("blank-page").as_int() + 1;
        for (int i = 0; i < pageBreaks; ++i) {
            Pb *pb = new Pb();
            section->AddChild(pb);
        }
    }

    if (node.attribute("new-system").as_bool()) {
        Sb *sb = new Sb();
        section->AddChild(sb);
    }

    if (std::string(node.child("measure-numbering").text().as_string()) == "none") {
        m_doc->GetFirstScoreDef()->SetMnumVisible(BOOLEAN_false);
    }
}

void MusicXmlInput::ReadMusicXmlPrintLayout(
    pugi::xml_node node, int index, short int nbStaves, const short int staffOffset)
{
    assert(node);

    musicxml::SystemLayout layout;
    double tenths = 0.0;
    if (ReadDistance(node.child("system-layout").child("system-distance"), tenths)) {
        layout.m_systemDistance = tenths;
    }
    for (pugi::xml_node staffLayout : node.children("staff-layout")) {
        // The number is the staff's within the part, 1 if not given
        const int number = staffLayout.attribute("number") ? staffLayout.attribute("number").as_int() : 1;
        if ((number < 1) || (number > nbStaves)) continue;
        const int n = number + staffOffset;
        // Never on the first staff: the system distance places it
        if (n == 1) continue;
        if (!ReadDistance(staffLayout.child("staff-distance"), tenths)) continue;
        layout.m_staffDistances.try_emplace(n, tenths);
    }
    if (!layout.m_systemDistance && layout.m_staffDistances.empty()) return;

    // The first value read for a measure wins: from the first part in score order, or the first <print>
    musicxml::SystemLayout &measureLayout = m_systemLayouts[index];
    if (!measureLayout.m_systemDistance) measureLayout.m_systemDistance = layout.m_systemDistance;
    for (const auto &[n, distance] : layout.m_staffDistances) {
        measureLayout.m_staffDistances.try_emplace(n, distance);
    }
}

void MusicXmlInput::ReadMusicXmlDefaultsLayout(pugi::xml_node root, ScoreDef *scoreDef)
{
    assert(scoreDef);

    m_defaultStaffDistances.clear();
    m_systemLayouts.clear();

    double tenths = 0.0;
    if (ReadDistance(root.select_node("/score-partwise/defaults/system-layout/system-distance").node(), tenths)) {
        data_MEASUREMENTSIGNED spacing;
        spacing.SetVu(tenths / 5.0);
        scoreDef->SetSpacingSystem(spacing);
    }
    for (const pugi::xpath_node &staffLayout : root.select_nodes("/score-partwise/defaults/staff-layout")) {
        // The number is the staff's within each part, 1 if not given
        const pugi::xml_attribute number = staffLayout.node().attribute("number");
        const int staff = number ? number.as_int() : 1;
        if (staff < 1) continue;
        if (!ReadDistance(staffLayout.node().child("staff-distance"), tenths)) continue;
        m_defaultStaffDistances.try_emplace(staff, tenths);
    }
}

void MusicXmlInput::SetDefaultStaffDistances(StaffGrp *staffGrp, const short int staffOffset)
{
    assert(staffGrp);

    if (m_defaultStaffDistances.empty()) return;

    ListOfObjects staffDefs = staffGrp->FindAllDescendantsByType(STAFFDEF);
    for (Object *object : staffDefs) {
        StaffDef *staffDef = vrv_cast<StaffDef *>(object);
        assert(staffDef);
        // Never on the first staff: the system distance places it
        if (staffDef->GetN() == 1) continue;
        const auto distance = m_defaultStaffDistances.find(staffDef->GetN() - staffOffset);
        if (distance == m_defaultStaffDistances.end()) continue;
        data_MEASUREMENTSIGNED spacing;
        spacing.SetVu(distance->second / 5.0);
        staffDef->SetSpacing(spacing);
    }
}

void MusicXmlInput::InsertSystemLayouts(Section *section)
{
    assert(section);

    for (const auto &[index, layout] : m_systemLayouts) {
        Measure *measure = this->FindMeasureByCount(index);
        if (!measure || (measure->GetParent() != section)) {
            LogWarning("MusicXML import: The system and staff distances of measure %d could not be set", index + 1);
            continue;
        }
        ScoreDef *scoreDef = new ScoreDef();
        if (layout.m_systemDistance) {
            data_MEASUREMENTSIGNED spacing;
            spacing.SetVu(*layout.m_systemDistance / 5.0);
            scoreDef->SetSpacingSystem(spacing);
        }
        if (!layout.m_staffDistances.empty()) {
            StaffGrp *staffGrp = new StaffGrp();
            for (const auto &[n, distance] : layout.m_staffDistances) {
                StaffDef *staffDef = new StaffDef();
                staffDef->SetN(n);
                data_MEASUREMENTSIGNED spacing;
                spacing.SetVu(distance / 5.0);
                staffDef->SetSpacing(spacing);
                staffGrp->AddChild(staffDef);
            }
            scoreDef->AddChild(staffGrp);
        }
        // Just before the measure, after any page or system break and scoreDef that the measure's start brought
        section->InsertBefore(measure, scoreDef);
    }
    m_systemLayouts.clear();
}

bool MusicXmlInput::ReadDistance(pugi::xml_node node, double &tenths)
{
    if (!node) return false;
    std::istringstream stream(node.text().as_string());
    stream.imbue(std::locale::classic());
    double value = 0.0;
    if (!(stream >> value)) return false;
    // Nothing may follow the number
    std::string rest;
    if (stream >> rest) return false;
    if (!std::isfinite(value) || (value < 0.0)) return false;
    tenths = value;
    return true;
}

void MusicXmlInput::ReadMusicXmlSound(pugi::xml_node node, Measure *measure, Section *section)
{
    assert(node);
    assert(measure);
    assert(section);

    // get MEI tuning
    pugi::xpath_node meiTuning = node.select_node("play/other-play[@type='tuning-mei']");
    if (meiTuning) {
        const std::string value
            = std::regex_replace(meiTuning.node().text().as_string(), std::regex("(^\\s+|\\s+$)"), "");
        data_TEMPERAMENT temperament = TEMPERAMENT_NONE;
        if (value == "none" || value == "")
            temperament = TEMPERAMENT_NONE;
        else if (value == "equal")
            temperament = TEMPERAMENT_equal;
        else if (value == "just")
            temperament = TEMPERAMENT_just;
        else if (value == "mean")
            temperament = TEMPERAMENT_mean;
        else if (value == "pythagorean")
            temperament = TEMPERAMENT_pythagorean;
        else
            LogWarning("MusicXML import: Invalid MEI temperament '%s'", value.c_str());
        ScoreDef *scoreDef = GetOrCreateLastScoreDef(section);
        assert(scoreDef);
        scoreDef->SetTuneTemper(temperament);
    }

    // get custom (Ableton) tuning
    pugi::xpath_node abletonTuning = node.select_node("play/other-play[@type='tuning-ableton']");
    if (abletonTuning) {
        const std::string tuningDef
            = std::regex_replace(abletonTuning.node().text().as_string(), std::regex("(^\\s+|\\s+$)"), "");
        CustomTuning *tuning = new CustomTuning(tuningDef, m_doc, true);
        if (tuning->IsValid()) {
            ScoreDef *scoreDef = GetOrCreateLastScoreDef(section);
            assert(scoreDef);
            scoreDef->SetCustomTuning(tuning);
        }
        else {
            delete tuning;
            LogWarning("MusicXML import: Error parsing tuning definition");
        }
    }

    // segno
    if (node.attribute("segno")) {
        if (!m_sectionStart) m_sectionStart = musicxml::SectionInfo();
        m_sectionStart->m_label = node.attribute("segno").as_string();
        if (m_sectionStart->m_label.empty()) m_sectionStart->m_label = "segno";
    }

    // coda
    if (node.attribute("coda")) {
        if (!m_sectionStart) m_sectionStart = musicxml::SectionInfo();
        m_sectionStart->m_label = node.attribute("coda").as_string();
        if (m_sectionStart->m_label.empty()) m_sectionStart->m_label = "coda";
    }

    // forward-repeat
    if (HasAttributeWithValue(node, "forward-repeat", "yes")) {
        if (!m_sectionStart) m_sectionStart = musicxml::SectionInfo();
    }

    // dacapo
    if (HasAttributeWithValue(node, "dacapo", "yes")) {
        if (!m_sectionStop) m_sectionStop = musicxml::SectionInfo();
        m_jumpInfo
            = musicxml::JumpInfo(musicxml::JumpInfo::DACAPO, parseInts(node.attribute("time-only").as_string("1")));
    }

    // dalsegno
    if (node.attribute("dalsegno")) {
        if (!m_sectionStop) m_sectionStop = musicxml::SectionInfo();
        std::string label = node.attribute("dalsegno").as_string();
        if (label.empty()) label = "segno";
        m_jumpInfo = musicxml::JumpInfo(
            musicxml::JumpInfo::DALSEGNO, label, parseInts(node.attribute("time-only").as_string("1")));
    }

    // tocoda
    if (node.attribute("tocoda")) {
        if (!m_sectionStop) m_sectionStop = musicxml::SectionInfo();
        std::string label = node.attribute("tocoda").as_string();
        if (label.empty()) label = "coda";
        m_jumpInfo = musicxml::JumpInfo(
            musicxml::JumpInfo::TOCODA, label, parseInts(node.attribute("time-only").as_string("2")));
    }

    // fine
    if (node.attribute("fine")) {
        if (!m_sectionStop) m_sectionStop = musicxml::SectionInfo();
        m_fineInfo = musicxml::FineInfo(true);
    }

    // A tempo within a direction is already handled by ReadMusicXmlDirection
    const bool inDirection = IsElement(node.parent(), "direction");
    const float bpm = node.attribute("tempo").as_float();
    if (bpm > 0 && !inDirection) {
        const int offset = node.child("offset").text().as_int();
        const double timeStamp = (double)(m_durTotal + offset) * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0;
        Tempo *tempo = new Tempo();
        tempo->SetMidiBpm(bpm);
        tempo->SetTstamp(timeStamp);
        m_controlElements.push_back({ m_measureCounts.at(measure), tempo });
        m_tempoStack.push_back(tempo);
    }
}

bool MusicXmlInput::ReadMusicXmlBeamsAndTuplets(const pugi::xml_node &node, Layer *layer, bool isChord)
{
    // Only an opening beam needs to search siblings and compare its span to
    // neighbouring tuplets. Ordinary notes never build a vector of the measure.
    pugi::xpath_node beamStart;
    if (node.child("beam")) beamStart = node.select_node("beam[@number='1' and text()='begin']");
    pugi::xpath_node_set starts;
    if (node.child("notations") && !isChord) {
        starts = node.select_nodes("notations/tuplet[@type='start']");
        if (starts.size() > 1) starts.sort();
    }
    if (!beamStart) {
        for (const auto &start : starts) this->ReadMusicXmlTupletStart(node, start.node(), layer);
        return true;
    }
    pugi::xpath_node currentMeasure = node.select_node("ancestor::measure");

    pugi::xml_node beamEnd = node.select_node("./following-sibling::note[beam[@number='1' and text()='end']]").node();
    pugi::xml_node tupletEnd = node.select_node("./following-sibling::note[notations/tuplet[@type='stop']]").node();

    const auto measureNodeChildren = currentMeasure.node().children();
    std::vector<pugi::xml_node> currentMeasureNodes(measureNodeChildren.begin(), measureNodeChildren.end());
    // The outer tuplet can outlast the beam while the inner one fits inside it.
    // Open in written order, inserting the beam just outside the first tuplet
    // whose matching stop falls on or before the beam end.
    if (!starts.empty()) {
        bool opened = false;
        for (const auto &start : starts) {
            pugi::xml_node end = tupletEnd;
            if (starts.size() > 1) {
                const int number = start.node().attribute("number").as_int(1);
                end = pugi::xml_node();
                for (auto next = node; next && !end; next = next.next_sibling("note")) {
                    if (next.child("voice").text().as_int(1) != node.child("voice").text().as_int(1)) continue;
                    for (const auto &stop : next.select_nodes("notations/tuplet[@type='stop']")) {
                        if (stop.node().attribute("number").as_int(1) == number) end = next;
                    }
                }
            }
            if (!opened && std::find(currentMeasureNodes.begin(), currentMeasureNodes.end(), end)
                    <= std::find(currentMeasureNodes.begin(), currentMeasureNodes.end(), beamEnd)) {
                this->ReadMusicXmlBeamStart(node, beamStart.node(), layer);
                opened = true;
            }
            this->ReadMusicXmlTupletStart(node, start.node(), layer);
        }
        if (!opened) this->ReadMusicXmlBeamStart(node, beamStart.node(), layer);
    }
    // If note is a start of the beam only - check if there is a tuplet starting/ending in the span of
    // the whole duration of this beam
    else {
        // find whether there is a tuplet that starts during the span of the beam
        pugi::xpath_node nextTupletStart
            = node.select_node("./following-sibling::note[notations/tuplet[@type='start']]").node();

        // find start and end of the beam
        const auto beamStartIterator = std::find(currentMeasureNodes.begin(), currentMeasureNodes.end(), node);
        const auto beamEndIterator = std::find(beamStartIterator, currentMeasureNodes.end(), beamEnd);

        // find staff number for the corresponding elements - we do not want to match beam start on one staff with beam
        // end on another
        pugi::xpath_node nodeStaff = node.select_node("staff");
        pugi::xpath_node endBeamStaff = beamEnd.select_node("staff");

        if (beamEndIterator == currentMeasureNodes.end()
            || (nodeStaff && endBeamStaff
                && (nodeStaff.node().text().as_int() != endBeamStaff.node().text().as_int()))) {
            std::string measureName = (currentMeasure.node().attribute("id"))
                ? currentMeasure.node().attribute("id").as_string()
                : currentMeasure.node().attribute("number").as_string();
            LogDebug("MusicXML import: Beam without end in measure %s treated as <beamSpan>", measureName.c_str());
            return false;
        }
        // form vector of the beam nodes and find whether there are tuplets that start or end within the beam
        std::vector<pugi::xml_node> beamNodes(beamStartIterator, beamEndIterator + 1);
        bool isTupletStartInBeam
            = (beamNodes.end() != std::find(beamNodes.begin(), beamNodes.end(), nextTupletStart.node()));
        bool isTupletEndInBeam = (beamNodes.end() != std::find(beamNodes.begin(), beamNodes.end(), tupletEnd));
        // in case if there is only start/end of the tuplet in the beam, then we need to use beamSpan instead
        if ((tupletEnd != beamEnd) && (isTupletStartInBeam != isTupletEndInBeam)) {
            // TODO: same call as in else-case is intentional. Proper beamSpan support will need to be implemented
            // before this case can be handled correctly
            this->ReadMusicXmlBeamStart(node, beamStart.node(), layer);
        }
        else {
            this->ReadMusicXmlBeamStart(node, beamStart.node(), layer);
        }
    }

    return true;
}

void MusicXmlInput::ReadMusicXmlTupletStart(const pugi::xml_node &node, const pugi::xml_node &tupletStart, Layer *layer)
{
    // TODO <tuplet> does not support child <tabGrp>

    if (!tupletStart) return;

    Tuplet *tuplet = new Tuplet();
    this->SetMarkID(tuplet, node, tupletStart);
    this->AddLayerElement(layer, tuplet);
    m_elementStackMap.at(layer).push_back(tuplet);
    // A time-modification is the aggregate duration ratio. The written
    // tuplet numbers, when supplied, describe this level alone.
    const pugi::xml_node modification = node.child("time-modification");
    int num = modification.child("actual-notes").text().as_int();
    int numbase = modification.child("normal-notes").text().as_int();
    const auto readLevel = [](pugi::xml_node mark, const char *side) {
        return mark.child(side).child("tuplet-number").text().as_int();
    };
    const int actual = readLevel(tupletStart, "tuplet-actual");
    const int normal = readLevel(tupletStart, "tuplet-normal");
    const auto factorOut = [&](int other, int otherBase) {
        if (other <= 0 || otherBase <= 0 || num <= 0 || numbase <= 0) return;
        if (num % other == 0 && numbase % otherBase == 0) {
            num /= other;
            numbase /= otherBase;
        }
        else {
            // Some exporters reduce the product before writing it.
            const long long n = static_cast<long long>(num) * otherBase;
            const long long d = static_cast<long long>(numbase) * other;
            const auto g = std::gcd(n, d);
            if (n / g > SHRT_MAX || d / g > SHRT_MAX) return;
            num = n / g;
            numbase = d / g;
        }
    };
    if (!actual || !normal) {
        const Tuplet *parent = vrv_cast<const Tuplet *>(tuplet->GetFirstAncestor(TUPLET));
        if (parent) {
            factorOut(parent->GetNum(), parent->GetNumbase());
        }
        else if (const auto inner = tupletStart.select_node("following-sibling::tuplet[@type='start']").node()) {
            const int innerNum = readLevel(inner, "tuplet-actual");
            const int innerBase = readLevel(inner, "tuplet-normal");
            if (innerNum && innerBase) {
                factorOut(innerNum, innerBase);
            }
            else {
                // Without either level's numbers, the first note beyond the
                // inner stop has the outer ratio, unless both stop together.
                const int outerNo = tupletStart.attribute("number").as_int(1);
                const int innerNo = inner.attribute("number").as_int(1);
                bool closed = false, finished = false, found = false;
                for (auto next = node; next && !finished; next = next.next_sibling("note")) {
                    if (next.child("voice").text().as_int(1) != node.child("voice").text().as_int(1)
                        || next.child("grace") || next.child("chord")) continue;
                    if (closed) {
                        const pugi::xml_node ratio = next.child("time-modification");
                        if (ratio && !next.select_node("notations/tuplet[@type='start']")) {
                            num = ratio.child("actual-notes").text().as_int(num);
                            numbase = ratio.child("normal-notes").text().as_int(numbase);
                            found = true;
                        }
                        break;
                    }
                    for (const auto &stop : next.select_nodes("notations/tuplet[@type='stop']")) {
                        const int number = stop.node().attribute("number").as_int(1);
                        if (number == innerNo) closed = true;
                        if (number == outerNo) finished = true;
                    }
                }
                if (!found && num > 0 && numbase > 0) {
                    const int n = std::sqrt(num);
                    const int d = std::sqrt(numbase);
                    if ((n * n == num) && (d * d == numbase)) {
                        num = n;
                        numbase = d;
                    }
                }
            }
        }
    }
    if (actual > 0) num = actual;
    if (normal > 0) numbase = normal;
    if (num > 0 && num <= SHRT_MAX) tuplet->SetNum(num);
    if (numbase > 0 && numbase <= SHRT_MAX) tuplet->SetNumbase(numbase);
    tuplet->SetNumPlace(tuplet->AttTupletVis::StrToStaffrelBasic(tupletStart.attribute("placement").as_string()));
    tuplet->SetBracketPlace(tuplet->AttTupletVis::StrToStaffrelBasic(tupletStart.attribute("placement").as_string()));
    tuplet->SetNumFormat(ConvertTupletNumberValue(tupletStart.attribute("show-number").as_string()));
    if (HasAttributeWithValue(tupletStart, "show-number", "none")) tuplet->SetNumVisible(BOOLEAN_false);
    tuplet->SetBracketVisible(ConvertWordToBool(tupletStart.attribute("bracket").as_string()));
    if (HasAttributeWithValue(tupletStart.parent(), "print-object", "no")) {
        tuplet->SetNumVisible(BOOLEAN_false);
        tuplet->SetBracketVisible(BOOLEAN_false);
    }
}

void MusicXmlInput::ReadMusicXmlBeamStart(const pugi::xml_node &node, const pugi::xml_node &beamStart, Layer *layer)
{
    if (!beamStart || (node.select_node("notations/ornaments/tremolo[@type='start']"))) return;
    if (m_elementStackMap.at(layer).size() > 0 && m_elementStackMap.at(layer).back()->Is(BEAM)) {
        LogDebug("MusicXML import: Adding a beam to a beam");
        if (!node.child("grace")) return;
    }

    Beam *beam = new Beam();
    if (beamStart.attribute("id")) beam->SetID(beamStart.attribute("id").as_string());
    if (beamStart.attribute("fan")) beam->SetForm(ConvertBeamFanToForm(beamStart.attribute("fan").as_string()));
    this->AddLayerElement(layer, beam);
    m_elementStackMap.at(layer).push_back(beam);
}

void MusicXmlInput::ReadMusicXmlTies(const pugi::xml_node &node, Layer *layer, Note *note, Measure *measure)
{
    pugi::xpath_node_set xmlTies = node.select_nodes("notations/tied");
    for (pugi::xpath_node_set::const_iterator it = xmlTies.begin(); it != xmlTies.end(); ++it) {
        pugi::xml_node xmlTie = (*it).node();
        std::string tieType = xmlTie.attribute("type").as_string();

        if (tieType.empty()) {
            continue;
        }
        else if (tieType == "stop") { // Match the most recent open tie or defer matching.
            if (!m_tieStack.empty() && this->MatchTieNotes(m_tieStack.back().m_note, note)
                && (m_tieStack.back().m_layerNum == layer->GetN())) {
                m_tieStack.back().m_tie->SetEndid("#" + note->GetID());
                // Folio: the stop's relative-x and relative-y move the end (endho, endvo)
                this->SetSpanEndOffsets(m_tieStack.back().m_tie, xmlTie);
                m_tieStack.pop_back();
            }
            else {
                // Folio: the stop keeps its node, to give its offsets to the tie it is matched to (MatchTies)
                this->CloseTie(note, layer->GetN(), xmlTie);
            }
        }
        // if we have start attribute - start new tie
        else if (tieType == "start") {
            Tie *tie = new Tie();
            // color
            tie->SetColor(xmlTie.attribute("color").as_string());
            // placement and orientation
            tie->SetCurvedir(InferCurvedir(xmlTie));
            tie->SetLform(tie->AttLineRendBase::StrToLineform(xmlTie.attribute("line-type").as_string()));
            if (xmlTie.attribute("id")) tie->SetID(xmlTie.attribute("id").as_string());
            // Folio: the start's relative-x and relative-y move the start (startho, startvo), as a slur's
            this->SetSpanStartOffsets(tie, xmlTie);
            // add it to the stack
            m_controlElements.push_back({ m_measureCounts.at(measure), tie });
            this->OpenTie(note, tie, layer->GetN());
        }
        // or add lv element if let-ring attribute present
        else if (tieType == "let-ring") {
            Lv *lv = new Lv();
            // color
            lv->SetColor(xmlTie.attribute("color").as_string());
            // placement and orientation
            lv->SetCurvedir(InferCurvedir(xmlTie));
            lv->SetLform(lv->AttLineRendBase::StrToLineform(xmlTie.attribute("line-type").as_string()));
            if (xmlTie.attribute("id")) lv->SetID(xmlTie.attribute("id").as_string());
            // add it to the stack
            m_controlElements.push_back({ m_measureCounts.at(measure), lv });
            // set startid to the current note and set second timestamp (endpoint) right away, since we're going to link
            // <lv> not to another element, but to timestamp
            lv->SetStartid("#" + note->GetID());
            double tstamp = std::min(static_cast<double>(m_layerEndTimes[layer]), m_durTotal + 2.0);
            tstamp = std::max(tstamp, m_durTotal + 1.25);
            lv->SetTstamp2({ 0, tstamp * (double)m_meterUnit / (4.0 * m_ppq) + 1 });
        }
    }
}

Clef *MusicXmlInput::ConvertClef(const pugi::xml_node &clef)
{
    pugi::xml_node clefSign = clef.child("sign");
    if (clefSign && (std::string(clefSign.text().as_string()) != "none")) {
        Clef *meiClef = new Clef();
        meiClef->SetColor(clef.attribute("color").as_string());
        meiClef->SetVisible(ConvertWordToBool(clef.attribute("print-object").as_string()));
        if (clef.attribute("id")) {
            meiClef->SetID(clef.attribute("id").as_string());
        }
        meiClef->SetShape(meiClef->AttClefShape::StrToClefshape(GetContent(clefSign).substr(0, 4)));

        // clef line
        pugi::xml_node clefLine = clef.child("line");
        if (clefLine.text()) {
            if (meiClef->GetShape() != CLEFSHAPE_perc) {
                meiClef->SetLine(clefLine.text().as_int());
            }
        }
        else {
            switch (meiClef->GetShape()) {
                case CLEFSHAPE_C: meiClef->SetLine(3); break;
                case CLEFSHAPE_F: meiClef->SetLine(4); break;
                case CLEFSHAPE_G: meiClef->SetLine(2); break;
                case CLEFSHAPE_TAB: meiClef->SetLine(5); break;
                default: break;
            }
        }

        // clef octave change
        pugi::xml_node clefOctaveChange = clef.child("clef-octave-change");
        if (clefOctaveChange) {
            short int change = clefOctaveChange.text().as_int();
            switch (abs(change)) {
                case 1: meiClef->SetDis(OCTAVE_DIS_8); break;
                case 2: meiClef->SetDis(OCTAVE_DIS_15); break;
                case 3: meiClef->SetDis(OCTAVE_DIS_22); break;
                default: break;
            }
            if (change < 0) {
                meiClef->SetDisPlace(STAFFREL_basic_below);
            }
            else if (change > 0) {
                meiClef->SetDisPlace(STAFFREL_basic_above);
            }
        }
        return meiClef;
    }

    return NULL;
}

KeySig *MusicXmlInput::ConvertKey(const pugi::xml_node &key)
{
    KeySig *keySig = new KeySig();
    keySig->SetVisible(ConvertWordToBool(key.attribute("print-object").as_string()));
    if (key.attribute("id")) {
        keySig->SetID(key.attribute("id").as_string());
    }
    if (key.child("fifths")) {
        short int fifths = key.child("fifths").text().as_int();
        std::string keySigStr;
        if (fifths < 0) {
            keySigStr = StringFormat("%df", abs(fifths));
        }
        else if (fifths > 0) {
            keySigStr = StringFormat("%ds", fifths);
        }
        else {
            keySigStr = "0";
        }
        keySig->SetSig(keySig->AttKeySigLog::StrToKeysignature(keySigStr));

        if (key.child("cancel")) {
            keySig->SetCancelaccid(CANCELACCID_before);
        }
        if (key.child("mode")) {
            const std::string xmlMode = key.child("mode").text().as_string();
            if (std::strncmp(xmlMode.c_str(), "none", 4)) {
                keySig->SetMode(keySig->AttKeySigAnl::StrToMode(xmlMode));
            }
        }
    }
    else if (key.child("key-step")) {
        for (pugi::xml_node keyStep : key.children("key-step")) {
            KeyAccid *keyAccid = new KeyAccid();
            keyAccid->SetPname(ConvertStepToPitchName(keyStep.text().as_string()));
            if (std::strncmp(keyStep.next_sibling().name(), "key-alter", 9) == 0) {
                data_ACCIDENTAL_GESTURAL accidValue = ConvertAlterToAccid(keyStep.next_sibling().text().as_float());
                keyAccid->SetAccid(Att::AccidentalGesturalToWritten(accidValue));
                if (std::strncmp(keyStep.next_sibling().next_sibling().name(), "key-accidental", 14) == 0) {
                    keyAccid->SetAccid(
                        this->ConvertAccidentalToAccid(keyStep.next_sibling().next_sibling().text().as_string()));
                    keyAccid->SetGlyphName(keyStep.next_sibling().next_sibling().attribute("smufl").as_string());
                }
                else if (!keyAccid->HasAccid()) {
                    LogWarning("MusicXML import: Could not properly set keyAccid");
                }
            }
            keySig->AddChild(keyAccid);
        }
    }

    return keySig;
}

std::set<data_PITCHNAME> MusicXmlInput::ConvertKeyAlteredPitches(const pugi::xml_node &key)
{
    std::set<data_PITCHNAME> alteredPitches;
    if (key.child("fifths")) {
        const int fifths = key.child("fifths").text().as_int();
        const std::string order = (fifths > 0) ? "FCGDAEB" : "BEADGCF";
        for (int i = 0; i < std::min(abs(fifths), 7); ++i) {
            alteredPitches.insert(ConvertStepToPitchName(std::string(1, order.at(i))));
        }
    }
    else {
        for (pugi::xml_node keyStep : key.children("key-step")) {
            const pugi::xml_node keyAlter = keyStep.next_sibling("key-alter");
            if (keyAlter && (keyAlter.text().as_float() != 0.0)) {
                alteredPitches.insert(ConvertStepToPitchName(keyStep.text().as_string()));
            }
        }
    }
    return alteredPitches;
}

ScoreDef *MusicXmlInput::GetOrCreateLastScoreDef(Section *section)
{
    assert(section);

    // return the ScoreDef that's after last measure in the section
    // if not found, create it
    ScoreDef *scoreDef = vrv_cast<ScoreDef *>(section->GetLast(SCOREDEF));
    Measure *measure = vrv_cast<Measure *>(section->GetLast(MEASURE));
    if (!measure || !scoreDef || scoreDef->GetIdx() < measure->GetIdx()) {
        scoreDef = new ScoreDef();
        section->AddChild(scoreDef);
    }
    return scoreDef;
}

beamRend_FORM MusicXmlInput::ConvertBeamFanToForm(const std::string &value)
{
    if (value == "accel") return beamRend_FORM_acc;
    if (value == "none") return beamRend_FORM_norm;
    if (value == "rit") return beamRend_FORM_rit;

    return beamRend_FORM_NONE;
}

curvature_CURVEDIR MusicXmlInput::CombineCurvedir(curvature_CURVEDIR startDir, curvature_CURVEDIR stopDir)
{
    if (startDir == curvature_CURVEDIR_NONE) {
        return stopDir;
    }
    else if ((startDir != stopDir) && (stopDir != curvature_CURVEDIR_NONE)) {
        return curvature_CURVEDIR_mixed;
    }
    else {
        return startDir;
    }
}

//////////////////////////////////////////////////////////////////////////////
// String to attribute converters

std::string MusicXmlInput::PitchAlterToString(data_PITCHNAME pname, float alter)
{
    std::string noteName(1, (pname - 1 + ('C' - 'A')) % 7 + 'A');
    std::string pitchAlter = noteName + std::to_string(alter);
    return pitchAlter;
}

data_ACCIDENTAL_WRITTEN MusicXmlInput::ConvertAccidentalToAccid(const std::string &value)
{
    static const std::map<std::string, data_ACCIDENTAL_WRITTEN> Accidental2Accid{ //
        { "sharp", ACCIDENTAL_WRITTEN_s }, //
        { "natural", ACCIDENTAL_WRITTEN_n }, //
        { "flat", ACCIDENTAL_WRITTEN_f }, //
        { "double-sharp", ACCIDENTAL_WRITTEN_x }, //
        { "sharp-sharp", ACCIDENTAL_WRITTEN_ss }, //
        { "flat-flat", ACCIDENTAL_WRITTEN_ff }, //
        { "natural-sharp", ACCIDENTAL_WRITTEN_ns }, //
        { "natural-flat", ACCIDENTAL_WRITTEN_nf }, //
        { "quarter-flat", ACCIDENTAL_WRITTEN_1qf }, //
        { "quarter-sharp", ACCIDENTAL_WRITTEN_1qs }, //
        { "three-quarters-flat", ACCIDENTAL_WRITTEN_3qf }, //
        { "three-quarters-sharp", ACCIDENTAL_WRITTEN_3qs }, //
        { "sharp-down", ACCIDENTAL_WRITTEN_sd }, //
        { "sharp-up", ACCIDENTAL_WRITTEN_su }, //
        { "natural-down", ACCIDENTAL_WRITTEN_nd }, //
        { "natural-up", ACCIDENTAL_WRITTEN_nu }, //
        { "flat-down", ACCIDENTAL_WRITTEN_fd }, //
        { "flat-up", ACCIDENTAL_WRITTEN_fu }, //
        { "double-sharp-down", ACCIDENTAL_WRITTEN_xd }, //
        { "double-sharp-up", ACCIDENTAL_WRITTEN_xu }, //
        { "flat-flat-down", ACCIDENTAL_WRITTEN_ffd }, //
        { "flat-flat-up", ACCIDENTAL_WRITTEN_ffu }, //
        { "triple-sharp", ACCIDENTAL_WRITTEN_ts }, //
        { "triple-flat", ACCIDENTAL_WRITTEN_tf }, //
        { "slash-quarter-sharp", ACCIDENTAL_WRITTEN_bms }, //
        { "slash-sharp", ACCIDENTAL_WRITTEN_ks }, //
        { "slash-flat", ACCIDENTAL_WRITTEN_bf }, //
        { "double-slash-flat", ACCIDENTAL_WRITTEN_bmf }, //
        { "sori", ACCIDENTAL_WRITTEN_sori }, //
        { "koron", ACCIDENTAL_WRITTEN_koron }, //
        { "other", ACCIDENTAL_WRITTEN_NONE }
    };

    const auto result = Accidental2Accid.find(value);
    if (result != Accidental2Accid.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported accidental value '%s'", value.c_str());
    return ACCIDENTAL_WRITTEN_NONE;
}

data_ACCIDENTAL_GESTURAL MusicXmlInput::ConvertAlterToAccid(const float value)
{
    static const std::map<float, data_ACCIDENTAL_GESTURAL> Alter2Accid{
        { -3, ACCIDENTAL_GESTURAL_tf }, //
        { -2.5, ACCIDENTAL_GESTURAL_ffd }, //
        { -2, ACCIDENTAL_GESTURAL_ff }, //
        { -1.5, ACCIDENTAL_GESTURAL_fd }, //
        { -1, ACCIDENTAL_GESTURAL_f }, //
        { -0.5, ACCIDENTAL_GESTURAL_fu }, //
        { 0, ACCIDENTAL_GESTURAL_n }, //
        { 0.5, ACCIDENTAL_GESTURAL_sd }, //
        { 1, ACCIDENTAL_GESTURAL_s }, //
        { 1.5, ACCIDENTAL_GESTURAL_su }, //
        { 2, ACCIDENTAL_GESTURAL_ss }, //
        { 2.5, ACCIDENTAL_GESTURAL_xu }, //
        { 2, ACCIDENTAL_GESTURAL_ts } //
    };

    const auto result = Alter2Accid.find(value);
    if (result != Alter2Accid.end()) {
        return result->second;
    }

    return ACCIDENTAL_GESTURAL_NONE;
}

data_ARTICULATION MusicXmlInput::ConvertArticulations(const std::string &value)
{
    static const std::map<std::string, data_ARTICULATION> Articulations2Id{
        // articulations
        { "accent", ARTICULATION_acc }, //
        { "detached-legato", ARTICULATION_stacc }, //
        { "doit", ARTICULATION_doit }, //
        { "falloff", ARTICULATION_fall }, //
        { "plop", ARTICULATION_plop }, //
        { "scoop", ARTICULATION_scoop }, //
        { "soft-accent", ARTICULATION_acc_soft }, //
        { "spiccato", ARTICULATION_spicc }, //
        { "staccatissimo", ARTICULATION_stacciss }, //
        { "staccato", ARTICULATION_stacc }, //
        { "stress", ARTICULATION_stress }, // Folio: the call sites drop it without markFixes
        { "strong-accent", ARTICULATION_marc }, //
        { "tenuto", ARTICULATION_ten }, //
        { "unstress", ARTICULATION_unstress }, // Folio: the call sites drop it without markFixes
        // technical
        { "bend", ARTICULATION_bend }, //
        { "double-tongue", ARTICULATION_dbltongue }, //
        { "down-bow", ARTICULATION_dnbow }, //
        { "fingernails", ARTICULATION_fingernail }, //
        { "harmonic", ARTICULATION_harm }, //
        { "heel", ARTICULATION_heel }, //
        { "open-string", ARTICULATION_open }, //
        { "snap-pizzicato", ARTICULATION_snap }, //
        { "stopped", ARTICULATION_stop }, //
        { "toe", ARTICULATION_toe }, //
        { "triple-tongue", ARTICULATION_trpltongue }, //
        { "up-bow", ARTICULATION_upbow } //
    };

    const auto result = Articulations2Id.find(value);
    if (result != Articulations2Id.end()) {
        return result->second;
    }

    return ARTICULATION_NONE;
}

data_BARRENDITION MusicXmlInput::ConvertStyleToRend(const std::string &value, const bool repeat)
{
    if (value == "dashed") return BARRENDITION_dashed;
    if (value == "dotted") return BARRENDITION_dotted;
    if (value == "light-light") return BARRENDITION_dbl;
    if (value == "heavy-heavy") return BARRENDITION_dblheavy;
    if ((value == "light-heavy") && !repeat) return BARRENDITION_end;
    if (value == "heavy") return BARRENDITION_heavy;
    if (value == "none") return BARRENDITION_invis;
    if ((value == "heavy-light") && repeat) return BARRENDITION_rptstart;
    // if (value == "") return BARRENDITION_rptboth;
    if ((value == "light-heavy") && repeat) return BARRENDITION_rptend;
    if (value == "regular") return BARRENDITION_single;
    if (value == "short") return BARRENDITION_single;
    if (value == "tick") return BARRENDITION_single;
    LogWarning("MusicXML import: Unsupported bar-style '%s'", value.c_str());
    return BARRENDITION_NONE;
}

data_BOOLEAN MusicXmlInput::ConvertWordToBool(const std::string &value)
{
    if (value == "yes") return BOOLEAN_true;
    if (value == "no") return BOOLEAN_false;

    return BOOLEAN_NONE;
}

data_DURATION MusicXmlInput::ConvertTypeToDur(const std::string &value)
{
    static const std::map<std::string, data_DURATION> Type2Dur{
        { "maxima", DURATION_maxima }, // this is a mensural MEI value
        { "long", DURATION_long }, // mensural MEI value longa isn't supported
        { "breve", DURATION_breve }, //
        { "whole", DURATION_1 }, //
        { "half", DURATION_2 }, //
        { "quarter", DURATION_4 }, //
        { "eighth", DURATION_8 }, //
        { "16th", DURATION_16 }, //
        { "32nd", DURATION_32 }, //
        { "64th", DURATION_64 }, //
        { "128th", DURATION_128 }, //
        { "256th", DURATION_256 }, //
        { "512th", DURATION_512 }, //
        { "1024th", DURATION_1024 } //
    };

    const auto result = Type2Dur.find(value);
    if (result != Type2Dur.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported note-type-value '%s'", value.c_str());
    return DURATION_NONE;
}

repeatMarkLog_FUNC MusicXmlInput::ConvertJumpType(const std::string &value)
{
    static const std::map<std::string, repeatMarkLog_FUNC> Name2Jump{
        { "coda", repeatMarkLog_FUNC_coda }, //
        { "segno", repeatMarkLog_FUNC_segno }, //
    };

    const auto result = Name2Jump.find(value);
    if (result != Name2Jump.end()) {
        return result->second;
    }

    return repeatMarkLog_FUNC_NONE;
}

data_TEXTRENDITION MusicXmlInput::ConvertEnclosure(const std::string &value)
{
    static const std::map<std::string, data_TEXTRENDITION> Enclosure2Id{
        { "rectangle", TEXTRENDITION_box }, //
        { "square", TEXTRENDITION_box }, //
        { "oval", TEXTRENDITION_circle }, //
        { "circle", TEXTRENDITION_circle }, //
        { "triangle", TEXTRENDITION_tbox }, //
        { "diamond", TEXTRENDITION_dbox }, //
        { "none", TEXTRENDITION_none } //
    };

    const auto result = Enclosure2Id.find(value);
    if (result != Enclosure2Id.end()) {
        return result->second;
    }

    return TEXTRENDITION_NONE;
}

std::u32string MusicXmlInput::ConvertTypeToVerovioText(const std::string &value)
{
    static const std::map<std::string, std::u32string> Type2VerovioText{
        { "breve", U"\xECA0" }, //
        { "whole", U"\xECA2" }, //
        { "half", U"\xECA3" }, //
        { "quarter", U"\xECA5" }, //
        { "eighth", U"\xECA7" }, //
        { "16th", U"\xECA9" }, //
        { "32nd", U"\xECAB" }, //
        { "64th", U"\xECAD" }, //
        { "128th", U"\xECAF" }, //
        { "256th", U"\xECB1" }, //
        { "512th", U"\xECB3" }, //
        { "1024th", U"\xECB5" } //
    };

    const auto result = Type2VerovioText.find(value);
    if (result != Type2VerovioText.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported type '%s'", value.c_str());
    return std::u32string();
}

data_HEADSHAPE MusicXmlInput::ConvertNotehead(const std::string &value)
{
    static const std::map<std::string, data_HEADSHAPE_list> Notehead2Id{
        { "slash", HEADSHAPE_list_slash }, //
        { "triangle", HEADSHAPE_list_isotriangle }, //
        { "diamond", HEADSHAPE_list_diamond }, //
        { "square", HEADSHAPE_list_square }, //
        { "cross", HEADSHAPE_list_plus }, //
        { "x", HEADSHAPE_list_x }, //
        { "inverted triangle", HEADSHAPE_list_slash }, //
        { "arrow down", HEADSHAPE_list_slash }, //
        { "arrow up", HEADSHAPE_list_slash }, //
        { "circle dot", HEADSHAPE_list_circle } //
    };

    data_HEADSHAPE hs;
    // MEI has no circle-x list value. U+E0B3 (noteheadCircleX) is the glyph Verovio actually draws.
    if (value == "circle-x") {
        hs.SetHexnum(SMUFL_E0B3_noteheadCircleX);
        return hs;
    }

    const auto result = Notehead2Id.find(value);
    if (result != Notehead2Id.end()) {
        hs.SetHeadShapeList(result->second);
    }
    return hs;
}

data_LINESTARTENDSYMBOL MusicXmlInput::ConvertLineEndSymbol(const std::string &value)
{
    static const std::map<std::string, data_LINESTARTENDSYMBOL> LineEndSymbol2Id{
        { "up", LINESTARTENDSYMBOL_angleup }, //
        { "down", LINESTARTENDSYMBOL_angledown }, //
        { "arrow", LINESTARTENDSYMBOL_arrow }, //
        { "Hauptstimme", LINESTARTENDSYMBOL_H }, //
        { "Nebenstimme", LINESTARTENDSYMBOL_N }, //
        { "none", LINESTARTENDSYMBOL_none }, //
        { "plain", LINESTARTENDSYMBOL_NONE } //
    };

    const auto result = LineEndSymbol2Id.find(value);
    if (result != LineEndSymbol2Id.end()) {
        return result->second;
    }

    return LINESTARTENDSYMBOL_NONE;
}

data_MIDIVALUE MusicXmlInput::ConvertDynamicsToMidiVal(const float dynamics)
{
    if (dynamics > 0.0) {
        int mididynam = int(dynamics * 90.0 / 100.0 + 0.5);
        return std::max(1, std::min(127, mididynam));
    }
    return 0;
}

data_PITCHNAME MusicXmlInput::ConvertStepToPitchName(const std::string &value)
{
    static const std::map<std::string, data_PITCHNAME> Step2PitchName{
        { "C", PITCHNAME_c }, //
        { "D", PITCHNAME_d }, //
        { "E", PITCHNAME_e }, //
        { "F", PITCHNAME_f }, //
        { "G", PITCHNAME_g }, //
        { "A", PITCHNAME_a }, //
        { "B", PITCHNAME_b } //
    };

    const auto result = Step2PitchName.find(value);
    if (result != Step2PitchName.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported step value '%s'", value.c_str());
    return PITCHNAME_NONE;
}

curvature_CURVEDIR MusicXmlInput::InferCurvedir(const pugi::xml_node slurOrTie)
{
    const std::string orientation = slurOrTie.attribute("orientation").as_string();
    if (orientation == "over") return curvature_CURVEDIR_above;
    if (orientation == "under") return curvature_CURVEDIR_below;

    const std::string placement = slurOrTie.attribute("placement").as_string();
    if (placement == "above") return curvature_CURVEDIR_above;
    if (placement == "below") return curvature_CURVEDIR_below;

    return curvature_CURVEDIR_NONE;
}

fermataVis_SHAPE MusicXmlInput::ConvertFermataShape(const std::string &value)
{
    static const std::map<std::string, fermataVis_SHAPE> FermataShape2Id{
        { "normal", fermataVis_SHAPE_curved }, //
        { "angled", fermataVis_SHAPE_angular }, //
        { "square", fermataVis_SHAPE_square }, //
        { "double-angled", fermataVis_SHAPE_angular }, //
        { "double-square", fermataVis_SHAPE_square } //
    };

    const auto result = FermataShape2Id.find(value);
    if (result != FermataShape2Id.end()) {
        return result->second;
    }

    return fermataVis_SHAPE_NONE;
}

pedalLog_DIR MusicXmlInput::ConvertPedalTypeToDir(const std::string &value)
{
    static const std::map<std::string, pedalLog_DIR> PedalType2Dir{
        { "start", pedalLog_DIR_down }, //
        { "stop", pedalLog_DIR_up }, //
        { "sostenuto", pedalLog_DIR_down }, //
        { "change", pedalLog_DIR_bounce } //
    };

    const auto result = PedalType2Dir.find(value);
    if (result != PedalType2Dir.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported type '%s' for pedal", value.c_str());
    return pedalLog_DIR_NONE;
}

sylLog_CON MusicXmlInput::ConvertElisionToCon(const pugi::xml_node elision)
{
    // The content of <elision> is printed between the two syllables it joins
    static const std::map<std::string, sylLog_CON> Elision2Con{
        { "\u00A0", sylLog_CON_s }, // no-break space
        { "-", sylLog_CON_d }, // hyphen-minus
        { "\u2010", sylLog_CON_d }, // hyphen
        { "_", sylLog_CON_u }, // low line
        { "~", sylLog_CON_t }, // tilde - not rendered
        { "\u02DC", sylLog_CON_t }, // small tilde - not rendered
        { "^", sylLog_CON_c }, // circumflex accent - not rendered
        { "\u02C6", sylLog_CON_c }, // modifier letter circumflex accent - not rendered
        { "\u02C7", sylLog_CON_v }, // caron - not rendered
        { "\u2040", sylLog_CON_i }, // character tie - not rendered
        { "\u2054", sylLog_CON_i }, // inverted undertie - not rendered
        { "\u203F", sylLog_CON_b } // undertie
    };

    static const std::map<std::string, sylLog_CON> Smufl2Con{
        { "lyricsHyphenBaseline", sylLog_CON_d }, //
        { "lyricsHyphenBaselineNonBreaking", sylLog_CON_d }, //
        { "lyricsElisionNarrow", sylLog_CON_b }, //
        { "lyricsElision", sylLog_CON_b }, //
        { "lyricsElisionWide", sylLog_CON_b } //
    };

    const std::string value = elision.text().as_string();

    // If there's no content, check for a @smufl attribute
    if (value.empty()) {
        const std::string glyph = elision.attribute("smufl").as_string();
        if (glyph.empty()) return sylLog_CON_b;

        const auto glyphResult = Smufl2Con.find(glyph);
        if (glyphResult != Smufl2Con.end()) {
            return glyphResult->second;
        }

        LogWarning("MusicXML import: Unsupported elision glyph '%s'", glyph.c_str());
        return sylLog_CON_b;
    }

    const auto result = Elision2Con.find(value);
    if (result != Elision2Con.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported elision symbol '%s'", value.c_str());
    return sylLog_CON_b;
}

tupletVis_NUMFORMAT MusicXmlInput::ConvertTupletNumberValue(const std::string &value)
{
    if (value == "actual") return tupletVis_NUMFORMAT_count;
    if (value == "both") return tupletVis_NUMFORMAT_ratio;
    return tupletVis_NUMFORMAT_NONE;
}

std::string MusicXmlInput::ConvertAlterToSymbol(const std::string &value, bool plusMinus)
{
    static const std::map<std::string, std::string> Alter2Symbol{
        { "-2", "𝄫" }, //
        { "-1", "♭" }, //
        { "0", "♮" }, //
        { "1", "♯" }, //
        { "2", "𝄪" } //
    };

    static const std::map<std::string, std::string> Alter2PlusMinus{
        { "-2", "--" }, //
        { "-1", "-" }, //
        { "0", "" }, //
        { "1", "+" }, //
        { "2", "++" } //
    };

    if (plusMinus) {
        const auto result = Alter2PlusMinus.find(value);
        if (result != Alter2PlusMinus.end()) {
            return result->second;
        }
    }
    else {
        const auto result = Alter2Symbol.find(value);
        if (result != Alter2Symbol.end()) {
            return result->second;
        }
    }

    return std::string();
}

std::string MusicXmlInput::ConvertKindToSymbol(const std::string &value)
{
    static const std::map<std::string, std::string> Kind2Symbol{
        { "major", "" }, // Use no symbol to avoid ambiguity of "C△".
        { "minor", "-" }, //
        { "augmented", "+" }, //
        { "diminished", "°" }, //
        { "dominant", "7" }, //
        { "major-seventh", "△7" }, //
        { "minor-seventh", "-7" }, //
        { "diminished-seventh", "°7" }, //
        { "augmented-seventh", "+7" }, //
        { "half-diminished", "ø" }, //
        { "major-minor", "-△7" }, //
        { "major-sixth", "6" }, //
        { "minor-sixth", "-6" }, //
        { "dominant-ninth", "9" }, //
        { "major-ninth", "△9" }, //
        { "minor-ninth", "-9" }, //
        { "dominant-11th", "11" }, //
        { "major-11th", "△11" }, //
        { "minor-11th", "-11" }, //
        { "dominant-13th", "13" }, //
        { "major-13th", "△13" }, //
        { "minor-13th", "-13" }, //
        { "suspended-second", "sus2" }, //
        { "suspended-fourth", "sus4" }, //
        // Skipping "functional sixths": Neapolitan, Italian, French, German.
        // Skipping pedal (pedal-point bass)
        { "power", "5" } //
        // Skipping Tristan
    };

    const auto result = Kind2Symbol.find(value);
    if (result != Kind2Symbol.end()) {
        return result->second;
    }

    return std::string();
}

std::string MusicXmlInput::ConvertKindToText(const std::string &value)
{
    static const std::map<std::string, std::string> Kind2Text{
        { "major", "" }, //
        { "minor", "m" }, //
        { "augmented", "aug" }, //
        { "diminished", "dim" }, //
        { "dominant", "7" }, //
        { "major-seventh", "Maj7" }, //
        { "minor-seventh", "m7" }, //
        { "diminished-seventh", "dim7" }, //
        { "augmented-seventh", "aug7" }, //
        { "half-diminished", "m7♭5" }, //
        { "major-minor", "mMaj7" }, //
        { "major-sixth", "6" }, //
        { "minor-sixth", "m6" }, //
        { "dominant-ninth", "9" }, //
        { "major-ninth", "Maj9" }, //
        { "minor-ninth", "m9" }, //
        { "dominant-11th", "11" }, //
        { "major-11th", "Maj11" }, //
        { "minor-11th", "m11" }, //
        { "dominant-13th", "13" }, //
        { "major-13th", "Maj13" }, //
        { "minor-13th", "m13" }, //
        { "suspended-second", "sus2" }, //
        { "suspended-fourth", "sus4" }, //
        // Skipping "functional sixths": Neapolitan, Italian, French, German.
        // Skipping pedal (pedal-point bass)
        { "power", "5" } //
        // Skipping Tristan
    };

    const auto result = Kind2Text.find(value);
    if (result != Kind2Text.end()) {
        return result->second;
    }

    return std::string();
}

std::string MusicXmlInput::ConvertDegreeToText(pugi::xml_node harmony, bool skipHidden)
{
    // Maps <kind> values to the first interval that can get an "add" prefix
    static const std::map<std::string, int> Kind2FirstAddable{
        { "major", 9 }, //
        { "minor", 9 }, //
        { "augmented", 9 }, //
        { "diminished", 9 }, //
        { "dominant", 11 }, //
        { "major-seventh", 11 }, //
        { "minor-seventh", 11 }, //
        { "diminished-seventh", 11 }, //
        { "augmented-seventh", 11 }, //
        { "half-diminished", 11 }, //
        { "major-minor", 11 }, //
        { "major-sixth", 11 }, //
        { "minor-sixth", 11 },

        // Skipping "dominant-ninth", "major-ninth" and "minor-ninth". An
        // additional 13 would not get an "add", implying to omit the 11, as the
        // 11 is regularly omitted anyway. Compare:
        //   https://music.stackexchange.com/questions/3732/

        // Skipping "dominant-11th", "major-11th" and "minor-11th".
        // 13 would no longer get an "add".

        // Skipping "dominant-13th", "major-13th" and "minor-13th". Nothing to
        // add anyway.

        { "suspended-second", 11 }, //
        { "suspended-fourth", 9 }, //

        // Skipping "functional sixths": Neapolitan, Italian, French, German.
        // Skipping pedal (pedal-point bass)

        { "power", 7 } //

        // Skipping Tristan
    };

    std::string degreeText = "";

    for (pugi::xml_node degree : harmony.children("degree")) {
        // Folio: with skipHidden (markFixes), a hidden degree adds nothing, its parentheses included
        if (skipHidden && std::string(degree.attribute("print-object").value()) == "no") {
            continue;
        }
        if (degreeText == "") {
            degreeText = "(";
        }

        pugi::xml_node typeNode = degree.child("degree-type");
        const std::string type = typeNode.text().as_string();
        pugi::xml_node valueNode = degree.child("degree-value");
        if (!valueNode) {
            // <degree-value> is required. Signal something is missing.
            degreeText += "?";
            continue;
        }
        const std::string degreeValue = valueNode.text().as_string();

        if (typeNode.attribute("text")) {
            degreeText += typeNode.attribute("text").as_string();
        }
        else {
            if (type == "subtract") {
                degreeText += "no";
            }
            else if (type == "add") {
                const std::string kind = harmony.child("kind").text().as_string();
                const auto result = Kind2FirstAddable.find(kind);

                if (result != Kind2FirstAddable.end()) {
                    int firstAddable = result->second;
                    if (std::stoi(degreeValue) >= firstAddable) {
                        degreeText += "add";
                    }
                }
            }
        }

        pugi::xml_node alterNode = degree.child("degree-alter");
        const std::string alter = alterNode.text().as_string();
        // degree-alter value of 0 is not rendered as natural, it's omitted.
        // (<degree-alter> is a required element, so assume it's there.)
        if (alter != "0") {
            const std::string plusMinus = alterNode.attribute("plus-minus").as_string();
            degreeText += ConvertAlterToSymbol(alter, plusMinus == "yes");
        }
        degreeText += degreeValue;
    }

    if (degreeText != "") {
        degreeText += ")";
    }

    return degreeText;
}

std::string MusicXmlInput::ConvertFigureGlyph(const std::string &value)
{
    static const std::map<std::string, std::string> FigureGlyphMap{
        { "sharp", "♯" }, //
        { "flat", "♭" }, //
        { "natural", "♮" }, //
        { "double-sharp", "𝄪" }, //
        { "flat-flat", "𝄫" }, //
        { "sharp-sharp", "♯♯" }, //
        { "backslash", "\xE2\x83\xA5" }, // utf-8 byte encoding for non-spacing backslash U+20E5
        { "slash", "\xCC\xB8" }, // utf-8 byte encoding for non-spacing slash U+0338
        { "cross", "+" } //
    };

    const auto result = FigureGlyphMap.find(value);
    if (result != FigureGlyphMap.end()) {
        return result->second;
    }

    return std::string();
}

bool MusicXmlInput::MeasureInExistingSection(const Measure *measure) const
{
    for (const auto &section : m_sections) {
        for (Measure *sectionMeasure : section.second) {
            if (sectionMeasure->GetID() == measure->GetID()) return true;
        }
    }
    return false;
}

void MusicXmlInput::SetFermataExternalSymbols(Fermata *fermata, const std::string &shape)
{
    // When MEI adds support for all of these shapes, this can be merged with ConvertFermataShape()
    static const std::map<std::string, std::string> fermataExtSymbolsAbove = { { "double-angled", "U+E4C2" },
        { "double-square", "U+E4C8" }, { "double-dot", "U+E4CA" }, { "half-curve", "U+E4CC" }, { "curlew", "U+E4D6" } };
    static const std::map<std::string, std::string> fermataExtSymbolsBelow = { { "double-angled", "U+E4C3" },
        { "double-square", "U+E4C9" }, { "double-dot", "U+E4CB" }, { "half-curve", "U+E4CD" }, { "curlew", "U+E4D6" } };

    if (const auto result = fermataExtSymbolsBelow.find(shape);
        (fermata->GetForm() == fermataVis_FORM_inv) && (result != fermataExtSymbolsBelow.end())) {
        AttModule::SetExternalsymbols(fermata, "glyph.num", result->second);
        AttModule::SetExternalsymbols(fermata, "glyph.auth", "smufl");
    }
    else if (const auto result = fermataExtSymbolsAbove.find(shape); result != fermataExtSymbolsAbove.end()) {
        AttModule::SetExternalsymbols(fermata, "glyph.num", result->second);
        AttModule::SetExternalsymbols(fermata, "glyph.auth", "smufl");
    }
}

void MusicXmlInput::ShapeFermata(Fermata *fermata, pugi::xml_node node)
{
    assert(fermata);

    // color
    fermata->SetColor(node.attribute("color").as_string());
    // shape
    fermata->SetShape(ConvertFermataShape(node.text().as_string()));
    // form and place
    if (HasAttributeWithValue(node, "type", "inverted")) {
        fermata->SetForm(fermataVis_FORM_inv);
        fermata->SetPlace(STAFFREL_below);
    }
    else if (HasAttributeWithValue(node, "type", "upright")) {
        fermata->SetForm(fermataVis_FORM_norm);
        fermata->SetPlace(STAFFREL_above);
    }
    this->SetFermataExternalSymbols(fermata, node.text().as_string());
    // Folio: a fermata's offsets, on a note, a rest or a barline
    this->SetOffsetsFromNode(fermata, node);
}

bool MusicXmlInput::IsMultirestMeasure(int index) const
{
    for (const auto &multiRest : m_multiRests) {
        if (index <= multiRest.first) return false;
        if (index <= multiRest.second) return true;
    }
    return false;
}

std::pair<std::vector<int>, int> MusicXmlInput::GetMeterSigGrpValues(const pugi::xml_node &node, MeterSigGrp *parent)
{
    pugi::xpath_node_set beats = node.select_nodes("beats");
    pugi::xpath_node_set beat_type = node.select_nodes("beat-type");
    int maxUnit = 0;
    std::vector<int> meterCounts;
    for (auto iter1 = beats.begin(), iter2 = beat_type.begin(); (iter1 != beats.end()) && (iter2 != beat_type.end());
        ++iter1, ++iter2) {
        // Process current beat/beat-type combination and add it to the meterSigGrp
        MeterSig *meterSig = new MeterSig();
        data_METERCOUNT_pair count = meterSig->AttMeterSigLog::StrToMetercountPair(iter1->node().text().as_string());
        meterSig->SetCount(count);
        int currentUnit = iter2->node().text().as_int();
        meterSig->SetUnit(currentUnit);
        parent->AddChild(meterSig);
        std::vector<int> currentCount;
        std::tie(currentCount, std::ignore) = meterSig->GetCount();
        // Process meterCount and meterUnit based on current/previous beats
        if (maxUnit == 0) maxUnit = currentUnit;
        if (maxUnit == currentUnit) {
            meterCounts.insert(meterCounts.end(), currentCount.begin(), currentCount.end());
        }
        else if (maxUnit > currentUnit) {
            int ratio = maxUnit / currentUnit;
            std::transform(currentCount.begin(), currentCount.end(), currentCount.begin(),
                [&ratio](int elem) -> int { return elem * ratio; });
            meterCounts.insert(meterCounts.end(), currentCount.begin(), currentCount.end());
        }
        else if (maxUnit < currentUnit) {
            int ratio = currentUnit / maxUnit;
            std::transform(meterCounts.begin(), meterCounts.end(), meterCounts.begin(),
                [&ratio](int elem) -> int { return elem * ratio; });
            meterCounts.insert(meterCounts.end(), currentCount.begin(), currentCount.end());
            maxUnit = currentUnit;
        }
    }

    return { meterCounts, maxUnit };
}

// Open lines and the control-element queue use MusicXML indices. MEI tstamp2
// advances by Measure objects instead. A rest before both ends cancels out.
int MusicXmlInput::GetTstampMeasureOffset(int start, int end) const
{
    if (start == end || m_multiRests.empty()) return end - start;
    const int first = start - GetMrestMeasuresCountBeforeIndex(start);
    const int last = end - GetMrestMeasuresCountBeforeIndex(end);
    return last - first;
}

int MusicXmlInput::GetMrestMeasuresCountBeforeIndex(int index) const
{
    int count = 0;
    for (const auto &multiRest : m_multiRests) {
        if (index <= multiRest.first) break;
        count += multiRest.second - multiRest.first;
    }
    return count;
}

std::string MusicXmlInput::GetOrnamentGlyphNumber(int attributes) const
{
    static std::map<int, std::string> precomposedNames = {
        { APPR_Above | FORM_Inverted, "U+E5C6" }, { APPR_Below | FORM_Inverted, "U+E5B5" },
        { APPR_Above | FORM_Normal, "U+E5C7" }, { APPR_Below | FORM_Normal, "U+E5B8" },
        { FORM_Inverted | DEP_Above, "U+E5BB" }, { FORM_Inverted | DEP_Below, "U+E5C8" }

        // these values need to be matched with proper SMuFL codes first
        /*, { FORM_Normal | DEP_Above, "U+????" },
        { FORM_Normal | DEP_Below, "U+????" }, { APPR_Above | FORM_Normal | DEP_Above, "U+????" },
        { APPR_Above | FORM_Normal | DEP_Above, "U+????" }, { APPR_Above | FORM_Normal | DEP_Below, "U+????" },
        { APPR_Below | FORM_Normal | DEP_Above, "U+????" }, { APPR_Below | FORM_Normal | DEP_Below, "U+????" },
        { APPR_Above | FORM_Inverted | DEP_Above, "U+????" }, { APPR_Above | FORM_Inverted | DEP_Below, "U+????" },
        { APPR_Below | FORM_Inverted | DEP_Above, "U+????" }, { APPR_Below | FORM_Inverted | DEP_Below, "U+????" }*/
    };

    return precomposedNames.end() != precomposedNames.find(attributes) ? precomposedNames[attributes] : "";
}

void MusicXmlInput::SetChordStaff(Layer *layer)
{
    // if all notes in the chord have @staff attribute set one for the chord as well
    Chord *chord = vrv_cast<Chord *>(m_elementStackMap.at(layer).back());
    if (!chord) return;

    const ArrayOfObjects &children = chord->GetChildren();
    auto it = find_if(children.begin(), children.end(), [](Object *object) {
        if (!object->Is(NOTE)) return false;
        Note *note = vrv_cast<Note *>(object);
        return !note->HasStaff();
    });
    if (it != chord->GetChildren().end()) return;

    // if all notes have @staff attribute, but it's not the same staff at least of one note - leave it as is
    const auto chordStaff = vrv_cast<Note *>(chord->GetFirst(NOTE))->GetStaff();
    it = find_if(children.begin(), children.end(), [&chordStaff](Object *object) {
        if (!object->Is(NOTE)) return false;
        Note *note = vrv_cast<Note *>(object);
        return (chordStaff != note->GetStaff());
    });
    if (it != chord->GetChildren().end()) return;

    // Now that we're sure that cross-staff is the same for all notes, we can set it to chord and clear of notes
    chord->SetStaff(chordStaff);
    for_each(children.begin(), children.end(), [](Object *object) {
        if (!object->Is(NOTE)) return;
        Note *note = vrv_cast<Note *>(object);
        note->ResetStaffIdent();
    });
}

void MusicXmlInput::SetChordStemLen(Layer *layer, const pugi::xml_node lastNote)
{
    Chord *chord = vrv_cast<Chord *>(m_elementStackMap.at(layer).back());
    if (!chord) return;
    const data_STEMDIRECTION stemDir = chord->GetStemDir();
    if ((stemDir != STEMDIRECTION_up) && (stemDir != STEMDIRECTION_down)) return;

    // The chord's notes, last first: as the chord was built, this note and the notes before it back to the first,
    // which has no <chord/>
    std::vector<pugi::xml_node> notes;
    for (pugi::xml_node note = lastNote; note; note = note.previous_sibling("note")) {
        notes.push_back(note);
        if (!note.child("chord")) break;
    }

    // Every note needs its default-y, measured from the top line of the same staff (a missing <staff> is 1). The stem
    // end comes from the first note, in document order, with a <stem default-y>.
    // A beamed chord (a note with <beam> begin, continue or end, in a beam or a beamSpan) gets no length: the beam
    // sets its stems, and a stem with a length would lose the tremolo-slash adjustment (Stem::AdjustSlashes).
    const int staffN = lastNote.child("staff").text().as_int(1);
    float tipY = 0;
    pugi::xml_attribute stemY;
    for (auto iter = notes.rbegin(); iter != notes.rend(); ++iter) {
        if (iter->select_node("beam[text()='begin' or text()='continue' or text()='end']")) return;
        const pugi::xml_attribute noteY = iter->attribute("default-y");
        if (!noteY || (iter->child("staff").text().as_int(1) != staffN)) return;
        const float y = noteY.as_float();
        if ((iter == notes.rbegin()) || ((stemDir == STEMDIRECTION_up) ? (y > tipY) : (y < tipY))) tipY = y;
        if (!stemY) stemY = iter->child("stem").attribute("default-y");
    }
    if (!stemY) return;

    // stem.len is in vu (tenths / 5) from the tip note: the highest for stem up, the lowest for stem down. Verovio
    // adds the chord's span itself, so the stem runs from the other end of the chord to the stem end.
    chord->SetStemLen(std::abs(stemY.as_float() - tipY) / 5);
}

int MusicXmlInput::PitchToMidi(const std::string &step, int alter, int octave)
{
    if (step.empty() || step[0] < 'A' || step[0] > 'G') return 0;

    // Distance in semitones from the octave's starting C to the given step
    //                                 A   B  C  D  E  F  G
    static const int octaveStart[] = { 9, 11, 0, 2, 4, 5, 7 };
    const int semitones = octave * 12 + octaveStart[step[0] - 'A'] + alter; // semitones from C0
    return semitones + 12; // MIDI note C4 = 60
}

void MusicXmlInput::MidiToPitch(int midi, std::string &step, int &alter, int &octave)
{
    const int semitones = midi - 12; // C0 = 0

    // 12 notes in an octave.  Ignore enharmonics, prefer B flat over A sharp.
    static const std::pair<const char *, int> octaveNotes[] = { { "C", 0 }, { "C", 1 }, { "D", 0 }, { "D", 1 },
        { "E", 0 }, { "F", 0 }, { "F", 1 }, { "G", 0 }, { "G", 1 }, { "A", 0 }, { "B", -1 }, { "B", 0 } };
    static_assert(sizeof(octaveNotes) / sizeof(octaveNotes[0]) == 12);

    octave = semitones / 12;
    step = octaveNotes[semitones % 12].first;
    alter = octaveNotes[semitones % 12].second;
}

#endif // NO_MUSICXML_SUPPORT

} // namespace vrv
