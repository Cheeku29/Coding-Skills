// Student Record Management - Frontend Logic

document.addEventListener("DOMContentLoaded", () => {
  // ---- DOM Elements ----
  const form = document.getElementById("studentForm");
  const nameInput = document.getElementById("name");
  const rollInput = document.getElementById("rollNo");
  const classInput = document.getElementById("classGrade");
  const cgpaInput = document.getElementById("cgpa");
  const submitBtn = document.getElementById("submitBtn");

  const tableBody = document.querySelector("#studentTable tbody");
  const noDataMessage = document.getElementById("noDataMessage");
  const searchInput = document.getElementById("searchInput");

  // LocalStorage key
  const STORAGE_KEY = "srms_students_v2";

  // ---- State ----
  let students = [];
  let isEditing = false;
  let currentEditId = null;

  // ---- Storage helpers ----
  function loadFromStorage() {
    const stored = localStorage.getItem(STORAGE_KEY);
    if (stored) {
      try {
        students = JSON.parse(stored);
      } catch (err) {
        students = [];
      }
    }
  }

  function saveToStorage() {
    localStorage.setItem(STORAGE_KEY, JSON.stringify(students));
  }

  // ---- UI helpers ----
  function toggleNoData(dataArr) {
    if (!dataArr || dataArr.length === 0) {
      noDataMessage.style.display = "block";
    } else {
      noDataMessage.style.display = "none";
    }
  }

  function renderTable(dataArr = students) {
    tableBody.innerHTML = "";

    dataArr.forEach((stu) => {
      const tr = document.createElement("tr");
      tr.innerHTML = `
                <td>${stu.roll}</td>
                <td>${stu.name}</td>
                <td>${stu.classGrade}</td>
                <td>${stu.cgpa}</td>
                <td>
                    <button class="btn-edit" data-id="${stu.id}">Edit</button>
                    <button class="btn-delete" data-id="${stu.id}">Delete</button>
                </td>
            `;
      tableBody.appendChild(tr);
    });

    toggleNoData(dataArr);
  }

  function resetForm() {
    form.reset();
    isEditing = false;
    currentEditId = null;
    submitBtn.textContent = "Save Student";
  }

  // ---- Form submit handler ----
  form.addEventListener("submit", (e) => {
    e.preventDefault();

    const name = nameInput.value.trim();
    const rollVal = rollInput.value.trim();
    const classGrade = classInput.value.trim();
    const cgpaVal = cgpaInput.value.trim();

    if (!name || !rollVal || !classGrade || !cgpaVal) {
      alert("Please fill in all fields.");
      return;
    }

    const roll = parseInt(rollVal, 10);
    const cgpa = parseFloat(cgpaVal);

    if (isNaN(roll) || isNaN(cgpa) || cgpa < 0 || cgpa > 10) {
      alert("Enter a valid Roll Number and CGPA between 0 and 10.");
      return;
    }

    // prevent duplicate roll number
    const duplicate = students.some(
      (s) => s.roll === roll && s.id !== currentEditId
    );
    if (duplicate) {
      alert("A student with this roll number already exists.");
      return;
    }

    if (isEditing && currentEditId !== null) {
      // update
      students = students.map((s) =>
        s.id === currentEditId ? { ...s, name, roll, classGrade, cgpa } : s
      );
    } else {
      // add new
      const newStudent = {
        id: Date.now(),
        name,
        roll,
        classGrade,
        cgpa,
      };
      students.push(newStudent);
    }

    saveToStorage();
    renderTable();
    resetForm();
  });

  // ---- Handle Edit / Delete via event delegation ----
  tableBody.addEventListener("click", (e) => {
    const target = e.target;
    const id = Number(target.dataset.id);

    if (target.classList.contains("btn-delete")) {
      if (!confirm("Are you sure you want to delete this record?")) return;

      students = students.filter((s) => s.id !== id);
      saveToStorage();

      // keep search filter active
      const term = searchInput.value.trim().toLowerCase();
      if (term) {
        const filtered = students.filter((s) =>
          s.name.toLowerCase().includes(term)
        );
        renderTable(filtered);
      } else {
        renderTable();
      }
    }

    if (target.classList.contains("btn-edit")) {
      const student = students.find((s) => s.id === id);
      if (!student) return;

      nameInput.value = student.name;
      rollInput.value = student.roll;
      classInput.value = student.classGrade;
      cgpaInput.value = student.cgpa;

      isEditing = true;
      currentEditId = id;
      submitBtn.textContent = "Update Student";

      window.scrollTo({ top: 0, behavior: "smooth" });
    }
  });

  // ---- Search ----
  searchInput.addEventListener("input", (e) => {
    const term = e.target.value.toLowerCase();

    const filtered = students.filter((s) =>
      s.name.toLowerCase().includes(term)
    );

    renderTable(filtered);
  });

  // ---- Initial load ----
  loadFromStorage();
  renderTable();
});
